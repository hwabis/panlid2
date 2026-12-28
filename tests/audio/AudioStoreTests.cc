#include "AudioStore.hh"
#include "panlid2/allocation/ResourceKeys.hh"
#include "panlid2/audio/Sample.hh"
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace panlid2;

namespace {

constexpr uint32_t kSampleRate = 8000;

void Put16(std::ofstream& out, uint16_t v) {
    out.put(static_cast<char>(v & 0xFF));
    out.put(static_cast<char>(v >> 8));
}
void Put32(std::ofstream& out, uint32_t v) {
    Put16(out, static_cast<uint16_t>(v & 0xFFFF));
    Put16(out, static_cast<uint16_t>(v >> 16));
}

// 16-bit mono silence at 8 kHz
std::string WriteSilentWav(const std::string& name, uint32_t frames = 800) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    const uint32_t bytes = frames * 2;
    std::ofstream out(path, std::ios::binary);
    out.write("RIFF", 4);
    Put32(out, 36 + bytes);
    out.write("WAVEfmt ", 8);
    Put32(out, 16);
    Put16(out, 1); // PCM
    Put16(out, 1); // mono
    Put32(out, kSampleRate);
    Put32(out, kSampleRate * 2);
    Put16(out, 2);
    Put16(out, 16);
    out.write("data", 4);
    Put32(out, bytes);
    const std::vector<char> silence(bytes, 0);
    out.write(silence.data(), static_cast<std::streamsize>(silence.size()));
    return path.string();
}

constexpr size_t kVoiceCap = 8;

} // namespace

TEST_CASE("Groups can be created, nested and set to any volume", "[AudioStore]") {
    AudioStore store{true};

    const AudioGroupKey music = store.CreateGroup();
    const AudioGroupKey effects = store.CreateGroup();
    const AudioGroupKey ui = store.CreateGroup(effects);

    CHECK(music.GetValue() != 0);
    CHECK(music != effects);
    CHECK(ui != effects);

    store.SetGroupVolume(AudioGroupKey{}, 0.5F);
    store.SetGroupVolume(music, 0.0F);
    store.SetGroupVolume(ui, 2.0F);  // clamped, not an error
    store.SetGroupVolume(ui, -1.0F); // clamped, not an error
}

TEST_CASE("An unknown group is rejected", "[AudioStore]") {
    AudioStore storeA{true};
    AudioStore storeB{true};
    const AudioGroupKey foreign = storeB.CreateGroup();

    // storeA has no groups, so storeB's group key (1) is out of range for it

    CHECK_THROWS_AS(storeA.CreateGroup(foreign), std::out_of_range);
    CHECK_THROWS_AS(storeA.SetGroupVolume(foreign, 1.0F), std::out_of_range);
    CHECK_THROWS_AS(storeA.GetSample("whatever.wav", foreign), std::out_of_range);
}

TEST_CASE("A default-constructed sample plays silently", "[AudioStore]") {
    const Sample none;
    CHECK_NOTHROW(none.Play());
}

TEST_CASE("A missing file gives a sample that plays silently", "[AudioStore]") {
    AudioStore store{true};
    const std::string missing = "definitely/not/here.wav";

    const Sample sample = store.GetSample(missing);
    CHECK_NOTHROW(sample.Play());
    CHECK(store.GetVoiceCount(missing) == 0);

    CHECK_NOTHROW(store.GetSample(missing).Play());
    CHECK(store.GetVoiceCount(missing) == 0);
}

TEST_CASE("A loaded sample starts with one voice", "[AudioStore]") {
    AudioStore store{true};
    const std::string wav = WriteSilentWav("panlid2_audio_load_test.wav");

    const Sample sample = store.GetSample(wav);

    CHECK(store.GetVoiceCount(wav) == 1);
}

TEST_CASE("Asking for the same sample again reuses its pool", "[AudioStore]") {
    AudioStore store{true};
    const std::string wav = WriteSilentWav("panlid2_audio_cache_test.wav", kSampleRate);

    const Sample first = store.GetSample(wav);
    first.Play();
    first.Play(); // second voice
    REQUIRE(store.GetVoiceCount(wav) == 2);

    const Sample again = store.GetSample(wav);
    again.Play();

    CHECK(store.GetVoiceCount(wav) >= 2);
}

TEST_CASE("Overlapping plays grow the voice pool", "[AudioStore]") {
    AudioStore store{true};
    const std::string wav = WriteSilentWav("panlid2_audio_grow_test.wav");
    const Sample sample = store.GetSample(wav);
    REQUIRE(store.GetVoiceCount(wav) == 1);

    sample.Play();
    sample.Play(); // second voice

    CHECK(store.GetVoiceCount(wav) == 2);
}

TEST_CASE("Finished sounds are reused without growing the voice pool", "[AudioStore]") {
    AudioStore store{true};
    const std::string wav = WriteSilentWav("panlid2_audio_reuse_test.wav"); // 0.1 s long
    const Sample sample = store.GetSample(wav);

    sample.Play();
    std::this_thread::sleep_for(std::chrono::milliseconds(200)); // let the 0.1 s finish
    sample.Play();

    CHECK(store.GetVoiceCount(wav) == 1);
}

TEST_CASE("The voice pool stops growing at the cap and extra plays are dropped", "[AudioStore]") {
    AudioStore store{true};
    // 1 s long, so none of the voices finish while the loop runs
    const std::string wav = WriteSilentWav("panlid2_audio_cap_test.wav", kSampleRate);
    const Sample sample = store.GetSample(wav);

    for (int i = 0; i < 50; ++i) {
        CHECK_NOTHROW(sample.Play());
    }

    CHECK(store.GetVoiceCount(wav) == kVoiceCap);
}

TEST_CASE("A sample can be played through master and through a group", "[AudioStore]") {
    AudioStore store{true};
    const std::string wav = WriteSilentWav("panlid2_audio_group_test.wav");

    const AudioGroupKey effects = store.CreateGroup();
    const Sample inMaster = store.GetSample(wav);
    const Sample inEffects = store.GetSample(wav, effects);

    CHECK_NOTHROW(inMaster.Play());
    CHECK_NOTHROW(inEffects.Play(0.25F));
    CHECK_NOTHROW(inEffects.Play(5.0F)); // clamped, not an error
}

TEST_CASE("The same file in two groups gets separate voice pools", "[AudioStore]") {
    AudioStore store{true};
    const std::string wav = WriteSilentWav("panlid2_audio_pools_test.wav", kSampleRate);

    const AudioGroupKey effects = store.CreateGroup();
    const Sample inMaster = store.GetSample(wav);
    const Sample inEffects = store.GetSample(wav, effects);
    REQUIRE(store.GetVoiceCount(wav) == 1);
    REQUIRE(store.GetVoiceCount(wav, effects) == 1);

    inMaster.Play();
    inMaster.Play(); // grows the master pool only

    CHECK(store.GetVoiceCount(wav) == 2);
    CHECK(store.GetVoiceCount(wav, effects) == 1);
}
