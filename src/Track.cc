#include "Track.hh"
#include "SoundHandle.hh"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <miniaudio.h>
#include <ratio>
#include <spdlog/spdlog.h>
#include <utility>

namespace panlid2 {

namespace {} // namespace

// todo fall back to StopwatchClock when handle_ == nullptr
Track::Track(std::unique_ptr<SoundHandle> handle) : handle_(std::move(handle)) {
    if (handle_ != nullptr) {
        if (const ma_result res = ma_sound_get_data_format(&handle_->Sound, nullptr, nullptr,
                                                           &sampleRate_, nullptr, 0);
            res != MA_SUCCESS || sampleRate_ == 0) {
            spdlog::error("Track: failed to get sample rate: {}", ma_result_description(res));
            sampleRate_ = 0;
        }
    }
}

void Track::Reset() {
    if (handle_ == nullptr) {
        return;
    }

    ma_sound_stop(&handle_->Sound);
    ma_sound_seek_to_pcm_frame(&handle_->Sound, 0);
}

void Track::Resume() {
    if (handle_ == nullptr) {
        return;
    }

    ma_sound_start(&handle_->Sound);
}

void Track::Pause() {
    if (handle_ == nullptr) {
        return;
    }

    ma_sound_stop(&handle_->Sound);
}

bool Track::Seek(std::chrono::duration<double, std::milli> position) {
    if (handle_ == nullptr || position.count() < 0.0) {
        return false;
    }

    if (sampleRate_ == 0) {
        return false;
    }

    const double seconds = position.count() / 1000.0;
    const auto frame =
        static_cast<ma_uint64>(std::llround(seconds * static_cast<double>(sampleRate_)));

    ma_uint64 length = 0;
    if (ma_sound_get_length_in_pcm_frames(&handle_->Sound, &length) == MA_SUCCESS && length > 0 &&
        frame > length) {
        return false;
    }

    return ma_sound_seek_to_pcm_frame(&handle_->Sound, frame) == MA_SUCCESS;
}

void Track::SetRate(double rate) {
    rate_ = std::max(0.0, rate);

    if (handle_ != nullptr) {
        ma_sound_set_pitch(&handle_->Sound, static_cast<float>(rate_));
    }
}

void Track::ResetSpeedAdjustments() { SetRate(1.0); }

std::chrono::duration<double, std::milli> Track::GetTime() const {
    if (handle_ == nullptr) {
        return {};
    }

    if (sampleRate_ == 0) {
        return {};
    }

    ma_uint64 frame = 0;
    if (ma_sound_get_cursor_in_pcm_frames(&handle_->Sound, &frame) != MA_SUCCESS) {
        return {};
    }

    const double milliseconds =
        (static_cast<double>(frame) / static_cast<double>(sampleRate_)) * 1000.0;
    return std::chrono::duration<double, std::milli>{milliseconds};
}

double Track::GetRate() const { return rate_; }

bool Track::IsRunning() const { return handle_ != nullptr && handle_->IsPlaying(); }

void Track::SetVolume(float volume) {
    if (handle_ != nullptr) {
        ma_sound_set_volume(&handle_->Sound, std::clamp(volume, 0.0F, 1.0F));
    }
}

void Track::SetLooping(bool looping) {
    if (handle_ != nullptr) {
        ma_sound_set_looping(&handle_->Sound, looping ? MA_TRUE : MA_FALSE);
    }
}

} // namespace panlid2
