#include "AudioStore.hh"
#include "SoundHandle.hh"
#include "Track.hh"
#include "panlid2/audio/ITrack.hh"
#include "panlid2/audio/Sample.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/threading/ThreadSafety.hh"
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
    std::map<std::pair<std::string, std::optional<AudioGroupKey>>, std::optional<SampleKey>>
        SampleCache;
    // sample key == index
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

    [[nodiscard]] ma_sound_group* FindGroup(std::optional<AudioGroupKey> group) const {
        if (!group.has_value()) {
            return nullptr;
        }
        if (group->GetValue() >= Groups.size()) {
            throw std::out_of_range(std::format("AudioStore: unknown group {}", group->GetValue()));
        }
        return Groups[group->GetValue()].get();
    }

    bool TryInit(bool useNullBackend) {
        ma_engine_config engineConfig = ma_engine_config_init();

        if (useNullBackend) {
            NullContext.emplace();
            constexpr std::array<ma_backend, 1> kBackends = {ma_backend_null};
            const ma_context_config contextConfig = ma_context_config_init();

            if (ma_result res = ma_context_init(kBackends.data(), kBackends.size(), &contextConfig,
                                                &*NullContext);
                res != MA_SUCCESS) {
                spdlog::error("AudioStore: ma_context_init failed: {}", ma_result_description(res));

                NullContext.reset();
                return false;
            }

            engineConfig.pContext = &*NullContext;
        }

        Engine.emplace();
        if (ma_result res = ma_engine_init(&engineConfig, &*Engine); res != MA_SUCCESS) {
            spdlog::error("AudioStore: ma_engine_init failed: {}", ma_result_description(res));

            Engine.reset();

            if (NullContext) {
                ma_context_uninit(&*NullContext);
                NullContext.reset();
            }

            return false;
        }

        return true;
    }
};

AudioStore::AudioStore(bool silent) : impl_(std::make_unique<Impl>()) {
    if (!silent && !impl_->TryInit(false)) {
        spdlog::error("AudioStore: no audio device, continuing without sound");
        silent = true;
    }

    if (silent && !impl_->TryInit(true)) {
        throw std::runtime_error("AudioStore: could not start the null audio backend");
    }
}

AudioStore::~AudioStore() = default;

AudioGroupKey AudioStore::CreateGroup(std::optional<AudioGroupKey> parent) {
    EnsureUpdateThread();

    ma_sound_group* parentNode = impl_->FindGroup(parent);
    auto group = std::make_unique<ma_sound_group>();
    const ma_result result = ma_sound_group_init(&*impl_->Engine, 0, parentNode, group.get());
    if (result != MA_SUCCESS) {
        throw std::runtime_error(std::format("AudioStore: ma_sound_group_init failed: {}",
                                             ma_result_description(result)));
    }

    const AudioGroupKey key{static_cast<uint32_t>(impl_->Groups.size())};
    impl_->Groups.push_back(std::move(group));
    return key;
}

void AudioStore::SetGroupVolume(std::optional<AudioGroupKey> group, float volume) {
    EnsureUpdateThread();

    volume = std::clamp(volume, 0.0F, 1.0F);
    ma_sound_group* node = impl_->FindGroup(group);
    if (node == nullptr) {
        ma_engine_set_volume(&*impl_->Engine, volume);
    } else {
        ma_sound_group_set_volume(node, volume);
    }
}

Sample AudioStore::GetSample(std::string path, std::optional<AudioGroupKey> group) {
    EnsureUpdateThread();

    ma_sound_group* node = impl_->FindGroup(group);
    const auto cacheKey = std::make_pair(path, group);

    if (auto cached = impl_->SampleCache.find(cacheKey); cached != impl_->SampleCache.end()) {
        return Sample{cached->second, this};
    }

    const std::filesystem::path p(path);
    const std::string fullPath = p.is_absolute() ? path : impl_->BasePath + path;

    auto sound = SoundHandle::FromFile(&*impl_->Engine, fullPath, MA_SOUND_FLAG_DECODE, node);
    if (sound == nullptr) {
        impl_->SampleCache.emplace(cacheKey, std::nullopt);
        return {};
    }

    SamplePool pool{.Group = node};
    pool.Voices.push_back(std::move(sound));

    const SampleKey sampleKey{impl_->Samples.size()};
    impl_->Samples.push_back(std::move(pool));
    impl_->SampleCache.emplace(cacheKey, sampleKey);
    return Sample{sampleKey, this};
}

void AudioStore::PlaySample(SampleKey key, float volume) {
    EnsureUpdateThread();

    if (key.GetValue() >= impl_->Samples.size()) {
        return;
    }

    SamplePool& pool = impl_->Samples[key.GetValue()];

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

std::unique_ptr<ITrack> AudioStore::GetTrack(std::string path, std::optional<AudioGroupKey> group) {
    EnsureUpdateThread();

    ma_sound_group* node = impl_->FindGroup(group);
    const std::filesystem::path p(path);
    const std::string fullPath = p.is_absolute() ? path : impl_->BasePath + path;

    auto sound = SoundHandle::FromFile(&*impl_->Engine, fullPath, MA_SOUND_FLAG_STREAM, node);
    return std::make_unique<Track>(std::move(sound));
}

size_t AudioStore::GetVoiceCount(const std::string& path,
                                 std::optional<AudioGroupKey> group) const {
    EnsureUpdateThread();

    const auto cached = impl_->SampleCache.find(std::make_pair(path, group));

    if (cached == impl_->SampleCache.end() || !cached->second.has_value()) {
        return 0;
    }

    return impl_->Samples[cached->second->GetValue()].Voices.size();
}

} // namespace panlid2
