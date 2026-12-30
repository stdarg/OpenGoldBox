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


def ctest(build, *arguments, **options):
    return subprocess.run(['ctest', '--test-dir', str(build), *arguments], capture_output=True,
                          text=True, errors='replace', **options)


def listed_tests(build, pattern):
    """The tests whose names match, as CTest describes them."""
    # -FA keeps CTest from adding the fixture setups that the matches need.
    shown = ctest(build, '--show-only=json-v1', '-FA', '.*', '-R', pattern)
    if shown.returncode != 0:
        sys.exit(shown.stderr)
    return json.loads(shown.stdout)['tests']


def exactly(name):
    return f'^{re.escape(name)}$'


def prepare(build, name):
    """Runs a test once, after the setups it needs, so that timed runs can leave them out."""
    # -FC leaves out the cleanups, which would remove what the timed runs still need.
    done = ctest(build, '-FC', '.*', '-R', exactly(name), '-V')
    require_ran(name, done)


def require_ran(name, done):
    # A skipped test takes no time, which would read as a large gain.
    if '***Skipped' in done.stdout or '***Not Run' in done.stdout:
        sys.exit(f'{name} did not run. Is OPENGOLD_GOLDBOX_DIR set to your games\' folder?')
    if done.returncode != 0:
        sys.exit((done.stdout + done.stderr)[-4000:] + f'\n{name} failed, so its time means nothing.')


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


def counting(command, counts):
    return ['perf', 'stat', '-x,', '-e', 'instructions:u', '-o', str(counts), '--', *command]


def counted_instructions(counts):
    """The total of perf's counts, or 0 when it could not count.

    A hybrid CPU has a line for each kind of core. A machine without a
    performance counter has words where the number goes.
    """
    total = 0
    for line in counts.read_text().splitlines():
        field = line.split(',')[0]
        if 'instructions' in line and field.isdigit():
            total += int(field)
    return total


def can_count_instructions():
    if not shutil.which('perf'):
        return False
    with tempfile.TemporaryDirectory() as folder:
        counts = Path(folder) / 'perf.csv'
        probe = subprocess.run(counting([sys.executable, '-c', ''], counts), capture_output=True)
        return probe.returncode == 0 and counted_instructions(counts) > 0


def children_cpu_seconds():
    """User and system time of finished child processes, or None on Windows."""
    try:
        import resource
    except ImportError:
        return None
    used = resource.getrusage(resource.RUSAGE_CHILDREN)
    return used.ru_utime + used.ru_stime


def one_run(build, name, count_instructions):
    # -FA leaves out every fixture's setup, which prepare has run, and cleanup.
    command = ['ctest', '--test-dir', str(build), '-FA', '.*', '-V', '-R', exactly(name)]
    with tempfile.TemporaryDirectory() as folder:
        counts = Path(folder) / 'perf.csv'
        if count_instructions:
            command = counting(command, counts)

        cpu_before = children_cpu_seconds()
        started = time.monotonic()
        done = subprocess.run(command, capture_output=True, text=True, errors='replace')
        result = {'wall': time.monotonic() - started}

        if cpu_before is not None:
            result['cpu'] = children_cpu_seconds() - cpu_before
        require_ran(name, done)
        if count_instructions:
            result['instructions'] = counted_instructions(counts)
    return result


def measure(args):
    tests = listed_tests(args.build, args.pattern)
    if not tests:
        sys.exit(f'No test matches {args.pattern!r}')
    count_instructions = can_count_instructions()
    results = {}
    for test in tests:
        name = test['name']
        prepare(args.build, name)
        runs = [one_run(args.build, name, count_instructions) for _ in range(args.runs)]
        results[name] = {key: statistics.median(run[key] for run in runs) for key in runs[0]}
        print(name, describe(results[name]), flush=True)

    if hasattr(os, 'getloadavg'):
        print(f'load average now: {os.getloadavg()[0]:.1f}')
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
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


def without_arguments(symbol):
    """A function's name without its argument list.

    Only the list that ends the name is cut: parentheses also appear in template
    arguments, in operator(), and in the function that holds a lambda.
    """
    name = symbol.removesuffix(' const')
    if not name.endswith(')'):
        return symbol
    depth = 0
    for at in range(len(name) - 1, -1, -1):
        depth += {')': 1, '(': -1}.get(name[at], 0)
        if depth == 0:
            head = name[:at]
            return symbol if not head or head.endswith('operator') else head
    return symbol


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
            symbol = re.sub(r'<.{40,}>', '<...>', without_arguments(symbol))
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
    # perf runs in the test's own folder, where a relative path would point elsewhere.
    args.out = args.out.resolve()
    tests = listed_tests(args.build, exactly(args.test))
    if len(tests) != 1:
        sys.exit(f'No test is named {args.test!r}')

    test = tests[0]
    properties = {p['name']: p['value'] for p in test['properties']}
    if 'ENVIRONMENT_MODIFICATION' in properties:
        sys.exit(f'{args.test} sets ENVIRONMENT_MODIFICATION, which profile does not apply, '
                 'so it would not run as it does in the suite.')
    prepare(args.build, args.test)

    environment = dict(os.environ)
    environment.update(entry.split('=', 1) for entry in properties.get('ENVIRONMENT', []))
    if args.live:
        environment = {k: v for k, v in environment.items() if not k.startswith('OPENGOLD_FIGHT_RECORD')}

    command = test['command']
    if args.godot:
        godot = Path(args.godot).resolve()
        # A symbol build is slower, so give it longer than the test allows.
        command = [f'-DGODOT={godot}' if part.startswith('-DGODOT=') else
                   '-DTEST_TIMEOUT=900' if part.startswith('-DTEST_TIMEOUT=') else part
                   for part in command]

    args.out.mkdir(parents=True, exist_ok=True)
    file_name = re.sub(r'[^\w.-]', '_', args.test)
    data = args.out / f'{file_name}.data'
    frequency = 199
    done = subprocess.run(['perf', 'record', '-q', '-e', 'task-clock', '-F', str(frequency),
                           '--call-graph', 'dwarf,16384', '-o', str(data), '--', *command],
                          env=environment, capture_output=True, text=True, errors='replace',
                          cwd=properties.get('WORKING_DIRECTORY', args.build))
    output = done.stdout + done.stderr
    if done.returncode != 0 or 'Skipped:' in output:
        sys.exit(output[-4000:] + f'\n{args.test} failed or was skipped')

    stacks = fold(data)
    folded = args.out / f'{file_name}.folded'
    folded.write_text(''.join(f'{stack} {count}\n' for stack, count in stacks.items()))
    data.unlink()
    summarize(stacks, frequency)
    print(f'\nFolded stacks: {folded}\nFor a flame graph: flamegraph.pl {folded} > graph.svg')


def positive(text):
    value = int(text)
    if value < 1:
        raise argparse.ArgumentTypeError('must be 1 or more')
    return value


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
    added.add_argument('--runs', type=positive, default=3, help='runs of each test; the median counts')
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
    if 'build' in args:
        args.build = args.build.resolve()
    args.run(args)


if __name__ == '__main__':
    main()
