#include "AudioStore.hh"
#include "TempSilentWav.hh"
#include "panlid2/allocation/ResourceKeys.hh"
#include "panlid2/audio/ITrack.hh"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cstdint>
#include <memory>
#include <ratio>
#include <string>
#include <thread>

using namespace panlid2;
using namespace panlid2::test;
using Ms = std::chrono::duration<double, std::milli>;

namespace {

constexpr uint32_t kTwoSeconds = test::TempSilentWav::kOneSecondFrames * 2;

void SleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

} // namespace

TEST_CASE("A new track is stopped at time zero with normal rate", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_new.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    CHECK_FALSE(track->IsRunning());
    CHECK(track->GetTime().count() == 0.0);
    CHECK(track->GetRate() == 1.0);
}

TEST_CASE("Resume starts the track and Pause stops it", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_resume.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->Resume();
    CHECK(track->IsRunning());

    track->Pause();
    CHECK_FALSE(track->IsRunning());
}

TEST_CASE("Time advances while running", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_advance.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->Resume();
    SleepMs(200);

    const double t = track->GetTime().count();
    CHECK(t > 50.0);
    CHECK(t < 1500.0);
}

TEST_CASE("Time stands still while paused", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_pause.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->Resume();
    SleepMs(100);
    track->Pause();
    SleepMs(50); // let the audio thread notice the stop
    const Ms first = track->GetTime();
    SleepMs(150);
    const Ms second = track->GetTime();

    CHECK(first.count() == second.count());
}

TEST_CASE("Seek moves the time and does not start playback", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_seek.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    CHECK(track->Seek(Ms{1000.0}));
    CHECK(track->GetTime().count() == Catch::Approx(1000.0).margin(50.0));
    CHECK_FALSE(track->IsRunning());
}

TEST_CASE("A negative seek is rejected and changes nothing", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_negseek.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);
    REQUIRE(track->Seek(Ms{500.0}));

    CHECK_FALSE(track->Seek(Ms{-1.0}));

    CHECK(track->GetTime().count() == Catch::Approx(500.0).margin(50.0));
}

TEST_CASE("Reset stops the track and returns to time zero", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_reset.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->Resume();
    SleepMs(100);
    track->Reset();
    SleepMs(50);

    CHECK_FALSE(track->IsRunning());
    CHECK(track->GetTime().count() == 0.0);
}

TEST_CASE("SetRate is reported back and ResetSpeedAdjustments restores 1", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_rate.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->SetRate(2.0);
    CHECK(track->GetRate() == 2.0);

    track->ResetSpeedAdjustments();
    CHECK(track->GetRate() == 1.0);
}

TEST_CASE("A faster rate makes time pass faster", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_fast.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->SetRate(2.0);
    track->Resume();
    SleepMs(400);

    CHECK(track->GetTime().count() > 500.0);
}

TEST_CASE("A rate of zero does not break the track", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_zero_rate.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->SetRate(0.0);
    track->Resume();
    SleepMs(100);

    // Back to normal: the track must recover and keep time
    track->SetRate(1.0);
    SleepMs(200);

    CHECK(track->GetRate() == 1.0);
    CHECK(track->GetTime().count() > 50.0);
}

TEST_CASE("A non-looping track stops at its end", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_end.wav", TempSilentWav::kOneSecondFrames / 10);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->Resume();
    SleepMs(300);

    CHECK_FALSE(track->IsRunning());
}

TEST_CASE("A looping track keeps running past its end", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_loop.wav", TempSilentWav::kOneSecondFrames / 10);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    track->SetLooping(true);
    track->Resume();
    SleepMs(300);

    CHECK(track->IsRunning());
}

TEST_CASE("Volume and looping calls are accepted", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_volume.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    CHECK_NOTHROW(track->SetVolume(0.5F));
    CHECK_NOTHROW(track->SetVolume(5.0F));  // clamped, not an error
    CHECK_NOTHROW(track->SetVolume(-1.0F)); // clamped, not an error
    CHECK_NOTHROW(track->SetLooping(true));
    CHECK_NOTHROW(track->SetLooping(false));
}

TEST_CASE("A track can be loaded into a group", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_group.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const AudioGroupKey music = store.CreateGroup();
    const auto track = store.GetTrack(wav, music);

    store.SetGroupVolume(music, 0.5F);
    track->Resume();

    CHECK(track->IsRunning());
}

TEST_CASE("A missing file gives a track that does nothing safely", "[Track]") {
    AudioStore store{true};

    const auto track = store.GetTrack("definitely/not/here.ogg");

    REQUIRE(track != nullptr);
    CHECK_NOTHROW(track->Resume());
    CHECK_NOTHROW(track->Pause());
    CHECK_NOTHROW(track->Reset());
    CHECK_NOTHROW(track->SetVolume(1.0F));
    CHECK_NOTHROW(track->SetLooping(true));
    CHECK_FALSE(track->Seek(Ms{100.0}));
    CHECK_FALSE(track->IsRunning());
    CHECK(track->GetTime().count() == 0.0);
    CHECK(track->GetRate() == 1.0);
}

TEST_CASE("Seeking past the end is rejected", "[Track]") {
    AudioStore store{true};
    const TempSilentWav wavFile("panlid2_track_pastend.wav", kTwoSeconds);
    const std::string wav = wavFile.GetPath();
    const auto track = store.GetTrack(wav);

    CHECK_FALSE(track->Seek(Ms{10000.0}));  // the track is 2 s long
    CHECK(track->GetTime().count() == 0.0); // unchanged
}
