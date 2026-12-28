#pragma once

#include <memory>
#include <miniaudio.h>
#include <spdlog/spdlog.h>
#include <string>

namespace panlid2 {

class SoundHandle {
  public:
    ma_sound Sound{};

    ~SoundHandle() {
        if (initialized_) {
            ma_sound_uninit(&Sound);
        }
    }
    SoundHandle(const SoundHandle&) = delete;
    SoundHandle& operator=(const SoundHandle&) = delete;

    [[nodiscard]] static std::unique_ptr<SoundHandle>
    FromFile(ma_engine* engine, const std::string& path, ma_uint32 flags, ma_sound_group* group) {
        auto* raw = new SoundHandle();

        if (const ma_result res =
                ma_sound_init_from_file(engine, path.c_str(), flags, group, nullptr, &raw->Sound);
            res != MA_SUCCESS) {
            spdlog::error("AudioStore: failed to load '{}': {}", path, ma_result_description(res));
            delete raw;
            return nullptr;
        }

        raw->initialized_ = true;
        return std::unique_ptr<SoundHandle>(raw);
    }

    [[nodiscard]] static std::unique_ptr<SoundHandle>
    CopyFrom(ma_engine* engine, ma_sound* source, ma_uint32 flags, ma_sound_group* group) {
        auto* raw = new SoundHandle();

        if (const ma_result res = ma_sound_init_copy(engine, source, flags, group, &raw->Sound);
            res != MA_SUCCESS) {
            spdlog::error("AudioStore: failed to copy sound: {}", ma_result_description(res));
            delete raw;
            return nullptr;
        }

        raw->initialized_ = true;
        return std::unique_ptr<SoundHandle>(raw);
    }

    [[nodiscard]] bool IsPlaying() const { return ma_sound_is_playing(&Sound) == MA_TRUE; }

  private:
    SoundHandle() = default;
    bool initialized_ = false;
};

} // namespace panlid2
