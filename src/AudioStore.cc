#include "AudioStore.hh"
#include "panlid2/allocation/ResourceKeys.hh"
#include "panlid2/audio/ITrack.hh"
#include "panlid2/audio/Sample.hh"
#include <SDL3/SDL_filesystem.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <map>
#include <memory>
#include <miniaudio.h>
#include <optional>
#include <ranges>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

constexpr size_t kMaxVoicesPerSample = 8;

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

// Voice pool for overlapping plays of the same audio file bound to the same group
struct SamplePool {
    ma_sound_group* Group = nullptr;
    std::vector<std::unique_ptr<SoundHandle>> Voices;
};

} // namespace

struct AudioStore::Impl {
    std::string BasePath;
    std::optional<ma_context> NullContext;
    std::optional<ma_engine> Engine;

    // key: <full path to sample, group key>
    std::map<std::pair<std::string, AudioGroupKey>, SampleKey> SampleCache;
    // sample key - 1 == index
    std::vector<SamplePool> Samples;
    // group key == index
    std::vector<std::unique_ptr<ma_sound_group>> Groups;

    Impl() {
        const char* base = SDL_GetBasePath();
        BasePath = (base != nullptr) ? base : "";
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;

    ~Impl() {
        Samples.clear();
        for (auto& group : std::views::reverse(Groups)) {
            ma_sound_group_uninit(group.get());
        }
        Groups.clear();
        if (Engine.has_value()) {
            ma_engine_uninit(&*Engine);
        }
        if (NullContext.has_value()) {
            ma_context_uninit(&*NullContext);
        }
    }

    [[nodiscard]] ma_sound_group* FindGroup(AudioGroupKey group) const {
        if (!group) {
            return nullptr;
        }
        if (group.GetValue() > Groups.size()) {
            throw std::out_of_range(std::format("AudioStore: unknown group {}", group.GetValue()));
        }
        return Groups[group.GetValue() - 1].get();
    }
};

AudioStore::AudioStore(bool silent) : impl_(std::make_unique<Impl>()) {
    ma_engine_config engineConfig = ma_engine_config_init();

    if (silent) {
        impl_->NullContext.emplace();
        std::array<ma_backend, 1> backends = {ma_backend_null};
        const ma_context_config contextConfig = ma_context_config_init();
        const ma_result result =
            ma_context_init(backends.data(), 1, &contextConfig, &*impl_->NullContext);
        if (result != MA_SUCCESS) {
            impl_->NullContext.reset();
            throw std::runtime_error(
                std::format("AudioStore: null backend failed: {}", ma_result_description(result)));
        }

        engineConfig.pContext = &*impl_->NullContext;
    }

    impl_->Engine.emplace();
    const ma_result result = ma_engine_init(&engineConfig, &*impl_->Engine);
    if (result != MA_SUCCESS) {
        impl_->Engine.reset();
        throw std::runtime_error(
            std::format("AudioStore: ma_engine_init failed: {}", ma_result_description(result)));
    }
}

AudioStore::~AudioStore() = default;

AudioGroupKey AudioStore::CreateGroup(AudioGroupKey parent) {
    ma_sound_group* parentNode = impl_->FindGroup(parent);
    auto group = std::make_unique<ma_sound_group>();
    const ma_result result = ma_sound_group_init(&*impl_->Engine, 0, parentNode, group.get());
    if (result != MA_SUCCESS) {
        throw std::runtime_error(std::format("AudioStore: ma_sound_group_init failed: {}",
                                             ma_result_description(result)));
    }

    impl_->Groups.push_back(std::move(group));
    return AudioGroupKey{static_cast<uint32_t>(impl_->Groups.size())};
}

void AudioStore::SetGroupVolume(AudioGroupKey group, float volume) {
    volume = std::clamp(volume, 0.0F, 1.0F);
    ma_sound_group* node = impl_->FindGroup(group);
    if (node == nullptr) {
        ma_engine_set_volume(&*impl_->Engine, volume);
    } else {
        ma_sound_group_set_volume(node, volume);
    }
}

Sample AudioStore::GetSample(std::string path, AudioGroupKey group) {
    ma_sound_group* node = impl_->FindGroup(group);
    const auto cacheKey = std::make_pair(path, group);

    if (auto cached = impl_->SampleCache.find(cacheKey); cached != impl_->SampleCache.end()) {
        return Sample{cached->second, this};
    }

    const std::filesystem::path p(path);
    const std::string fullPath = p.is_absolute() ? path : impl_->BasePath + path;

    auto sound = SoundHandle::FromFile(&*impl_->Engine, fullPath, MA_SOUND_FLAG_DECODE, node);
    if (sound == nullptr) {
        impl_->SampleCache.emplace(cacheKey, SampleKey{});
        return {};
    }

    SamplePool pool{.Group = node};
    pool.Voices.push_back(std::move(sound));
    impl_->Samples.push_back(std::move(pool));

    const SampleKey sampleKey{impl_->Samples.size()};
    impl_->SampleCache.emplace(cacheKey, sampleKey);
    return Sample{sampleKey, this};
}

void AudioStore::PlaySample(SampleKey key, float volume) {
    if (!key || key.GetValue() > impl_->Samples.size()) {
        return;
    }

    SamplePool& pool = impl_->Samples[key.GetValue() - 1];

    SoundHandle* chosen = nullptr;
    for (auto& voice : pool.Voices) {
        if (!voice->IsPlaying()) {
            chosen = voice.get();
            break;
        }
    }

    if (chosen == nullptr) {
        if (pool.Voices.size() >= kMaxVoicesPerSample) {
            return;
        }

        auto newSample = SoundHandle::CopyFrom(&*impl_->Engine, &pool.Voices[0]->Sound,
                                               MA_SOUND_FLAG_DECODE, pool.Group);
        if (newSample == nullptr) {
            return;
        }

        chosen = newSample.get();
        pool.Voices.push_back(std::move(newSample));
    }

    ma_sound_stop(&chosen->Sound);
    ma_sound_seek_to_pcm_frame(&chosen->Sound, 0);
    ma_sound_set_volume(&chosen->Sound, std::clamp(volume, 0.0F, 1.0F));
    ma_sound_start(&chosen->Sound);
}

std::unique_ptr<ITrack> AudioStore::GetTrack(std::string /*path*/, AudioGroupKey /*group*/) {
    return nullptr;
    // todo
}

size_t AudioStore::VoiceCount(const std::string& path, AudioGroupKey group) const {
    const auto cached = impl_->SampleCache.find(std::make_pair(path, group));

    if (cached == impl_->SampleCache.end() || !cached->second) {
        return 0;
    }

    return impl_->Samples[cached->second.GetValue() - 1].Voices.size();
}

} // namespace panlid2
