#include "opengold/speaker_audio.h"
#include "opengold/start_executable.h"
#include "installed_games.h"
#include "test_support.h"
#include "temporary_directory.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

using namespace opengold::por;

namespace
{
using Bytes = std::vector<std::uint8_t>;

void require(bool ok, const char *message)
{
    if (!ok)
    {
        throw std::runtime_error(message);
    }
}

using opengold::test::rejects;

void word(Bytes &b, std::size_t at, unsigned value)
{
    b.at(at) = value & 255;
    b.at(at + 1) = (value >> 8) & 255;
}

void command(Bytes &b, unsigned op, unsigned field, unsigned value)
{
    b.push_back(static_cast<std::uint8_t>(op));
    b.push_back(static_cast<std::uint8_t>(field));
    b.push_back(value & 255);
    b.push_back((value >> 8) & 255);
}

void packing()
{
    // One literal run and one fill run, read backwards, produce 16 bytes.
    Bytes file(32 + 16 + 18);
    word(file, 0, 0x5a4d);
    word(file, 8, 2);
    word(file, 20, 18);
    word(file, 22, 1);
    const Bytes packed{1, 2, 3, 4, 4, 0, 0xb3, 7, 12, 0, 0xb0, 255, 255, 255, 255, 255};
    std::copy(packed.begin(), packed.end(), file.begin() + 32);
    word(file, 48 + 12, 1);
    word(file, 48 + 14, 1);
    word(file, 48 + 16, 0x4252);
    const auto result = unpack_sound_executable(file);
    require(result.size() == 16 && result[0] == 1 && result[3] == 4 && result[15] == 7,
            "EXEPACK runs");
    auto bad = file;
    bad[41] = 255;
    rejects<std::runtime_error>(
        [&]
        {
            (void)unpack_sound_executable(bad);
        });
    bad = file;
    bad[42] = 0x90;
    rejects<std::runtime_error>(
        [&]
        {
            (void)unpack_sound_executable(bad);
        });
    bad = file;
    word(bad, 8, 0xffff);
    rejects<std::runtime_error>(
        [&]
        {
            (void)unpack_sound_executable(bad);
        });
    for (std::size_t i = 0; i < 32; ++i)
    {
        rejects<std::runtime_error>(
            [&]
            {
                (void)unpack_sound_executable(std::span(file).first(i));
            });
    }
    Bytes plain(32 + 4);
    word(plain, 0, 0x5a4d);
    word(plain, 8, 2);
    plain[32] = 91;
    require(unpack_sound_executable(plain).front() == 91, "Uncompressed image");
}

void sequences()
{
    Bytes data(16);
    command(data, 255, 10, 3);
    command(data, 255, 4, 1000);
    command(data, 255, 6, 100);
    command(data, 255, 38, 3);
    const auto loop = static_cast<unsigned>(data.size());
    command(data, 255, 0, 2);
    command(data, 254, 38, loop);
    command(data, 255, 10, 0);
    command(data, 255, 0, 0);
    const auto ticks = decode_speaker_sequence(data, {16, 0, 0, 0});
    require(ticks.size() == 7, "Loop duration");
    require(ticks[1].divisor == 1100 && ticks[5].divisor == 1500, "Pitch sweep");
    require(ticks[1].enabled && !ticks.back().enabled, "Speaker gate/termination");
    Bytes long_sound(16);
    command(long_sound, 255, 0, 16898);
    command(long_sound, 255, 0, 0);
    require(decode_speaker_sequence(long_sound, {16, 0, 0, 0}).size() == 16899,
            "A terminating sequence longer than 4096 ticks is valid");
    auto bad = data;
    bad[17] = 49;
    rejects<std::runtime_error>(
        [&]
        {
            (void)decode_speaker_sequence(bad, {16, 0, 0, 0});
        });
    // A note needs the driver's note dividers.
    bad = data;
    bad[16] = 0x00;
    rejects<std::runtime_error>(
        [&]
        {
            (void)decode_speaker_sequence(bad, {16, 0, 0, 0});
        });
    bad = data;
    command(bad, 254, 38, 65535);
    rejects<std::runtime_error>(
        [&]
        {
            (void)decode_speaker_sequence(bad,
                                          {static_cast<std::uint16_t>(bad.size() - 4), 0, 0, 0});
        });
    bad = Bytes(16);
    command(bad, 254, 38, 16);
    rejects<std::runtime_error>(
        [&]
        {
            (void)decode_speaker_sequence(bad, {16, 0, 0, 0});
        });
    bad = Bytes(16);
    command(bad, 255, 0, 65535);
    rejects<std::runtime_error>(
        [&]
        {
            (void)decode_speaker_sequence(bad, {16, 0, 0, 0});
        });
    // Table bytes and depth are signed. The second tick samples table byte -64.
    data = Bytes(16);
    data[1] = 192;
    command(data, 255, 10, 3);
    command(data, 255, 4, 1000);
    command(data, 255, 28, 0);
    command(data, 255, 36, 32);
    command(data, 255, 32, 16);
    command(data, 255, 34, 1024);
    command(data, 255, 0, 3);
    command(data, 255, 0, 0);
    const auto modulation = decode_speaker_sequence(data, {16, 0, 0, 0});
    require(modulation[1].divisor == 744 && modulation[2].divisor == 1000,
            "Signed modulation/wrap");
}

// Secret of the Silver Blades' songs play notes: the twelve dividers of the
// lowest octave, halved an octave up, with the level from the voice's envelope
// until the note's sustain runs out into the release (its fifth entry).
void notes_and_envelopes()
{
    Bytes data(48);
    word(data, 2, 4000); // The dividers at 2: the first semitone's.
    word(data, 28, 3);   // The envelope at 28: the level becomes 3 at once,
    word(data, 30, 0xffff);
    word(data, 44, 0); // and the release silences it.
    word(data, 46, 0xffff);
    command(data, 255, 22, 28);
    data.insert(data.end(), {0x00, 12 | 0x80, 4});   // Voice 0, an octave up, 4 ticks.
    data.insert(data.end(), {0x00, 0x7f | 0x80, 2}); // A rest of 2 ticks.
    command(data, 255, 0, 0);
    const auto ticks = decode_speaker_sequence(data, {48, 0, 0, 0}, 2);
    require(ticks.size() == 7, "Note and rest duration");
    for (std::size_t i = 0; i < 4; ++i)
    {
        require(ticks[i].enabled && ticks[i].divisor == 2000, "A note an octave up sounds");
    }
    require(!ticks[4].enabled && !ticks[6].enabled, "The release silences the note");

    // 0FAh clears the selected voice's synthesis fields, its level among them.
    data = Bytes(16);
    command(data, 255, 10, 3);
    command(data, 255, 4, 1000);
    data.push_back(0xfa);
    command(data, 255, 0, 2);
    command(data, 255, 0, 0);
    const auto cleared = decode_speaker_sequence(data, {16, 0, 0, 0});
    require(!cleared.empty() && !cleared[0].enabled, "A clear silences the voice");
}

void rendering()
{
    SoundEffect tone{2, "Synthetic", false, 5041, std::vector<SpeakerTick>(100, {1193, true})};
    const auto pcm = render_speaker_audio(tone);
    require(pcm.size() == 20280, "PIT duration to sample count");
    unsigned crossings = 0;
    for (std::size_t i = 1; i < pcm.size(); ++i)
    {
        if (pcm[i - 1] < 0 && pcm[i] >= 0)
        {
            ++crossings;
        }
    }
    require(crossings >= 421 && crossings <= 423, "Approximate 1 kHz tone frequency");
    tone.ticks.assign(3, {0, false});
    const auto silence = render_speaker_audio(tone);
    require(std::all_of(silence.begin(), silence.end(),
                        [](auto v)
                        {
                            return v == 0;
                        }),
            "Silence renders zero PCM");
}

// Each spelling is written with its own contents, from the weakest claim to
// the strongest, so the newest file is always the one that must win. A folder
// that ignores case keeps one file throughout, which still holds the newest.
void start_executable_spellings()
{
    namespace fs = std::filesystem;
    const opengold::test::TemporaryDirectory scratch("opengold-start-executable-spellings");
    const auto folder = scratch.path() / "game";
    require(!opengold::format::find_start_executable(folder), "A missing folder has no START.EXE");
    fs::create_directory(folder);
    require(!opengold::format::find_start_executable(folder), "An empty folder has no START.EXE");

    const auto winner_holds = [&](const char *name, const std::string &contents)
    {
        std::ofstream(folder / name, std::ios::binary) << contents;
        const auto start = opengold::format::find_start_executable(folder);
        require(start.has_value(), "A START.EXE of any spelling is found");
        std::ifstream input(*start, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input), {}) == contents;
    };

    require(winner_holds("Start.exe", "mixed"), "Start.exe is found when it is the only one");
    require(winner_holds("start.exe", "lower"), "start.exe wins over Start.exe");
    require(winner_holds("START.EXE", "upper"), "START.EXE wins over start.exe and Start.exe");
}

void installed()
{
    const auto directory = opengold::test::installed_game_folder(
        opengold::GoldBoxGame::pool_of_radiance); // Borrowed environment view.
    if (directory.empty())
    {
        std::cout << "Installed sound check skipped (Pool of Radiance's files are not here)\n";
        return;
    }
    const auto effects = load_sound_effects(directory);
    require(effects.size() == 21, "Complete sound directory");
    unsigned audible = 0;
    for (const auto &effect : effects)
    {
        const auto pcm = render_speaker_audio(effect);
        const auto energy = std::any_of(pcm.begin(), pcm.end(),
                                        [](auto v)
                                        {
                                            return v != 0;
                                        });
        require(energy == effect.audible(), "Decoded gate agrees with PCM energy");
        require(effect.audible() == (effect.id >= 2 && effect.id <= 20),
                "Audible and silent entries");
        audible += energy;
        std::cout << effect.id << " " << effect.name << ": " << effect.ticks.size() << " ticks, "
                  << pcm.size() << " samples\n";
    }
    require(audible == 19, "All original PC effects render");
}
} // namespace

int main()
{
    try
    {
        packing();
        sequences();
        notes_and_envelopes();
        rendering();
        start_executable_spellings();
        installed();
        std::cout << "Sound tests passed\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
