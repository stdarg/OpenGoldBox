#!/usr/bin/env python3
"""Find, measure, compare, and profile slow tests in a build folder.

The tests run with the command and environment CTest gives them, so what is
timed is what the suite runs. See ../SKILL.md.
"""
import argparse
import collections
import json
import os
import re
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path

PREPARE = 'opengold_godot_prepare'


def ctest(build, *arguments, **options):
    return subprocess.run(['ctest', '--test-dir', str(build), *arguments], capture_output=True,
                          text=True, errors='replace', **options)


def listed_tests(build, pattern):
    """The tests whose names match, as CTest describes them."""
    shown = ctest(build, '--show-only=json-v1', '-R', pattern)
    if shown.returncode != 0:
        sys.exit(shown.stderr)
    return [t for t in json.loads(shown.stdout)['tests'] if t['name'] != PREPARE]


def prepare(build, tests):
    """Builds the Godot test project once, so that it is not timed with a test."""
    if any(t['name'].startswith('opengold_godot_') for t in tests):
        done = ctest(build, '-R', f'^{PREPARE}$', '--output-on-failure')
        if done.returncode != 0:
            sys.exit(done.stdout + done.stderr)


def slowest(args):
    costs = args.build / 'Testing' / 'Temporary' / 'CTestCostData.txt'
    if not costs.is_file():
        sys.exit(f'{costs} is missing. Run ctest in {args.build} once first.')

    times = []
    for line in costs.read_text().splitlines():
        if line == '---':
            break
        name, _, seconds = line.rsplit(' ', 2)
        times.append((float(seconds), name))

    print(f'{"seconds":>9}  test (CTest\'s average over its runs)')
    for seconds, name in sorted(times, reverse=True)[:args.count]:
        print(f'{seconds:9.1f}  {name}')


def can_count_instructions():
    if not shutil.which('perf'):
        return False
    probe = subprocess.run(['perf', 'stat', '-e', 'instructions:u', '--', sys.executable, '-c', ''],
                           capture_output=True)
    return probe.returncode == 0


def children_cpu_seconds():
    """User and system time of finished child processes, or None on Windows."""
    try:
        import resource
    except ImportError:
        return None
    used = resource.getrusage(resource.RUSAGE_CHILDREN)
    return used.ru_utime + used.ru_stime


def one_run(build, name, count_instructions):
    command = ['ctest', '--test-dir', str(build), '-FA', 'godot_project', '-V',
               '-R', f'^{re.escape(name)}$']
    with tempfile.TemporaryDirectory() as folder:
        counts = Path(folder) / 'perf.csv'
        if count_instructions:
            command = ['perf', 'stat', '-x,', '-e', 'instructions:u', '-o', str(counts), '--', *command]

        cpu_before = children_cpu_seconds()
        started = time.monotonic()
        done = subprocess.run(command, capture_output=True, text=True, errors='replace')
        result = {'wall': time.monotonic() - started}

        if cpu_before is not None:
            result['cpu'] = children_cpu_seconds() - cpu_before
        if count_instructions:
            for line in counts.read_text().splitlines():
                if 'instructions' in line:
                    result['instructions'] = int(line.split(',')[0])

    # A skipped test takes no time, which would read as a large gain.
    if '***Skipped' in done.stdout or '***Not Run' in done.stdout:
        sys.exit(f'{name} did not run. Is OPENGOLD_GOLDBOX_DIR set to your games\' folder?')
    if done.returncode != 0:
        sys.exit(done.stdout[-4000:] + f'\n{name} failed, so its time means nothing.')
    return result


def measure(args):
    tests = listed_tests(args.build, args.pattern)
    if not tests:
        sys.exit(f'No test matches {args.pattern!r}')
    prepare(args.build, tests)
    count_instructions = can_count_instructions()
    results = {}
    for test in tests:
        name = test['name']
        runs = [one_run(args.build, name, count_instructions) for _ in range(args.runs)]
        results[name] = {key: statistics.median(run[key] for run in runs) for key in runs[0]}
        print(name, describe(results[name]), flush=True)

    if hasattr(os, 'getloadavg'):
        print(f'load average now: {os.getloadavg()[0]:.1f}')
    if args.out:
        args.out.write_text(json.dumps(results, indent=1))


def describe(result):
    parts = []
    if 'instructions' in result:
        parts.append(f'{result["instructions"] / 1e9:.2f} G instructions')
    if 'cpu' in result:
        parts.append(f'{result["cpu"]:.1f} CPU s')
    parts.append(f'{result["wall"]:.1f} s')
    return ', '.join(parts)


def compare(args):
    before, after = (json.loads(path.read_text()) for path in (args.before, args.after))
    for name in sorted(before.keys() & after.keys()):
        print(name)
        for key in ('instructions', 'cpu', 'wall'):
            old, new = before[name].get(key), after[name].get(key)
            if old and new:
                print(f'  {key:12} {old:>16,.1f} -> {new:>16,.1f}  {100 * (new - old) / old:+.1f}%')
    for name in sorted(before.keys() ^ after.keys()):
        print(f'{name}: only in one file')


def fold(data):
    """One perf recording as folded stacks, which flamegraph.pl also reads."""
    stacks, frames, command = collections.Counter(), [], ''
    script = subprocess.Popen(['perf', 'script', '-i', str(data), '--no-inline', '-F', 'comm,ip,sym,dso'],
                              stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
                              errors='replace')
    for line in script.stdout:
        if line.startswith(('\t', ' ')) and len(line.split()) > 1:
            symbol, _, library = line.strip().split(' ', 1)[1].rpartition(' (')
            symbol = symbol.replace('(anonymous namespace)::', '')
            symbol = re.sub(r'<.{40,}>', '<...>', re.sub(r'\(.*', '', symbol) or symbol)
            if symbol == '[unknown]':
                symbol = '[' + os.path.basename(library.rstrip(')')) + ']'
            frames.append(symbol.replace(';', ':'))
        elif line.strip():
            command = line.strip()
        elif frames:
            stacks[';'.join([command] + frames[::-1])] += 1
            frames = []
    if script.wait() != 0:
        sys.exit('perf script failed')
    return stacks


def summarize(stacks, frequency):
    total = sum(stacks.values())
    if not total:
        sys.exit('No samples. Is kernel.perf_event_paranoid too high?')

    own, inclusive = collections.Counter(), collections.Counter()
    for stack, count in stacks.items():
        frames = stack.split(';')
        own[frames[-1]] += count
        for frame in set(frames[1:]):
            inclusive[frame] += count

    print(f'{total} samples, about {total / frequency:.0f} CPU seconds')
    for title, counts, shown in (('self', own, 20), ('inclusive', inclusive, 50)):
        print(f'\n-- {title}')
        for frame, count in counts.most_common(shown):
            print(f'{100 * count / total:5.1f}% {frame[:150]}')


def profile(args):
    if not shutil.which('perf'):
        sys.exit('profile needs Linux perf. On macOS use Instruments (Time Profiler).')
    tests = listed_tests(args.build, f'^{re.escape(args.test)}$')
    if len(tests) != 1:
        sys.exit(f'No test is named {args.test!r}')
    prepare(args.build, tests)

    test = tests[0]
    properties = {p['name']: p['value'] for p in test['properties']}
    environment = dict(os.environ)
    environment.update(entry.split('=', 1) for entry in properties.get('ENVIRONMENT', []))
    if args.live:
        environment = {k: v for k, v in environment.items() if not k.startswith('OPENGOLD_FIGHT_RECORD')}

    command = test['command']
    if args.godot:
        # A symbol build is slower, so give it longer than the test allows.
        command = [f'-DGODOT={args.godot}' if part.startswith('-DGODOT=') else
                   '-DTEST_TIMEOUT=900' if part.startswith('-DTEST_TIMEOUT=') else part
                   for part in command]

    args.out.mkdir(parents=True, exist_ok=True)
    data = args.out / f'{args.test}.data'
    frequency = 199
    done = subprocess.run(['perf', 'record', '-q', '-e', 'task-clock', '-F', str(frequency),
                           '--call-graph', 'dwarf,16384', '-o', str(data), '--', *command],
                          env=environment, capture_output=True, text=True, errors='replace',
                          cwd=properties.get('WORKING_DIRECTORY', args.build))
    output = done.stdout + done.stderr
    if done.returncode != 0 or 'Skipped:' in output:
        sys.exit(output[-4000:] + f'\n{args.test} failed or was skipped')

    stacks = fold(data)
    folded = args.out / f'{args.test}.folded'
    folded.write_text(''.join(f'{stack} {count}\n' for stack, count in stacks.items()))
    data.unlink()
    summarize(stacks, frequency)
    print(f'\nFolded stacks: {folded}\nFor a flame graph: flamegraph.pl {folded} > graph.svg')


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(required=True)

    def command(name, run, help_text):
        added = commands.add_parser(name, help=help_text)
        added.set_defaults(run=run)
        return added

    def build_option(added):
        added.add_argument('--build', type=Path, default=Path('build/linux'),
                           help='configured and built folder (default: build/linux)')

    added = command('slowest', slowest, 'list the slowest tests of past runs')
    build_option(added)
    added.add_argument('-n', '--count', type=int, default=20)

    added = command('measure', measure, 'time matching tests, one at a time')
    build_option(added)
    added.add_argument('-R', '--pattern', required=True, help='CTest name pattern')
    added.add_argument('--runs', type=int, default=3, help='runs of each test; the median counts')
    added.add_argument('--out', type=Path, help='write the results as JSON')

    added = command('compare', compare, 'compare two result files')
    added.add_argument('before', type=Path)
    added.add_argument('after', type=Path)

    added = command('profile', profile, 'record one test with perf (Linux)')
    build_option(added)
    added.add_argument('test', help='exact test name')
    added.add_argument('--godot', help='a Godot built with symbols')
    added.add_argument('--live', action='store_true', help='play fights instead of replaying records')
    added.add_argument('--out', type=Path, default=Path('build/speedup-profile'))

    args = parser.parse_args()
    args.run(args)


if __name__ == '__main__':
    main()
