#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <format>
#include <stdexcept>

namespace panlid2 {

class SdlContext {
  public:
    explicit SdlContext(SDL_InitFlags flags) : initialized_(SDL_Init(flags)) {}
    ~SdlContext() {
        if (initialized_) {
            SDL_Quit();
        }
    }

    SdlContext(const SdlContext&) = delete;
    SdlContext& operator=(const SdlContext&) = delete;
    SdlContext(SdlContext&&) = delete;
    SdlContext& operator=(SdlContext&&) = delete;

    explicit operator bool() const { return initialized_; }

  private:
    bool initialized_ = false;
};

class SdlGpuDeviceWindowClaim {
  public:
    SdlGpuDeviceWindowClaim() = default;
    SdlGpuDeviceWindowClaim(SDL_GPUDevice* device, SDL_Window* window)
        : initialized_(SDL_ClaimWindowForGPUDevice(device, window)), device_(device),
          window_(window) {}
    ~SdlGpuDeviceWindowClaim() {
        if (initialized_) {
            SDL_ReleaseWindowFromGPUDevice(device_, window_);
        }
    }

    SdlGpuDeviceWindowClaim(const SdlGpuDeviceWindowClaim&) = delete;
    SdlGpuDeviceWindowClaim& operator=(const SdlGpuDeviceWindowClaim&) = delete;
    SdlGpuDeviceWindowClaim(SdlGpuDeviceWindowClaim&&) = delete;
    SdlGpuDeviceWindowClaim& operator=(SdlGpuDeviceWindowClaim&&) = delete;

    bool Reset(SDL_GPUDevice* device = nullptr, SDL_Window* window = nullptr) {
        if (initialized_) {
            SDL_ReleaseWindowFromGPUDevice(device_, window_);
            initialized_ = false;
        }

        device_ = device;
        window_ = window;

        if (device_ != nullptr && window_ != nullptr) {
            initialized_ = SDL_ClaimWindowForGPUDevice(device_, window_);
        }

        return initialized_;
    }

    explicit operator bool() const { return initialized_; }

  private:
    bool initialized_ = false;
    SDL_GPUDevice* device_ = nullptr;
    SDL_Window* window_ = nullptr;
};

template <typename T, auto DestroyFunc> class SdlHandle {
  public:
    SdlHandle() = default;
    explicit SdlHandle(T* handle) : handle_(handle) {}
    ~SdlHandle() { Reset(); }

    SdlHandle(const SdlHandle&) = delete;
    SdlHandle& operator=(const SdlHandle&) = delete;
    SdlHandle(SdlHandle&& other) noexcept : handle_(other.handle_) { other.handle_ = nullptr; }
    SdlHandle& operator=(SdlHandle&& other) noexcept {
        if (this != &other) {
            Reset(other.handle_);
            other.handle_ = nullptr;
        }
        return *this;
    }

    void Reset(T* next = nullptr) {
        if (handle_ != nullptr) {
            DestroyFunc(handle_);
        }
        handle_ = next;
    }

    // NOLINTNEXTLINE(readability-identifier-naming)
    [[nodiscard]] T* get() const noexcept { return handle_; }
    [[nodiscard]] T* operator->() const noexcept { return handle_; }
    operator T*() const { return handle_; }

  private:
    T* handle_ = nullptr;
};

using SdlWindowHandle = SdlHandle<SDL_Window, SDL_DestroyWindow>;
using SdlGpuDeviceHandle = SdlHandle<SDL_GPUDevice, SDL_DestroyGPUDevice>;
using SdlSurfaceHandle = SdlHandle<SDL_Surface, SDL_DestroySurface>;

template <typename T, auto ReleaseFunc> class SdlGpuHandle {
  public:
    SdlGpuHandle() = default;
    SdlGpuHandle(SDL_GPUDevice* device, T* handle) noexcept : device_(device), handle_(handle) {}
    ~SdlGpuHandle() { Reset(); }

    SdlGpuHandle(const SdlGpuHandle&) = delete;
    SdlGpuHandle& operator=(const SdlGpuHandle&) = delete;
    SdlGpuHandle(SdlGpuHandle&& other) noexcept : device_(other.device_), handle_(other.handle_) {
        other.device_ = nullptr;
        other.handle_ = nullptr;
    }
    SdlGpuHandle& operator=(SdlGpuHandle&& other) noexcept {
        if (this != &other) {
            Reset(other.device_, other.handle_);
            other.device_ = nullptr;
            other.handle_ = nullptr;
        }
        return *this;
    }

    void Reset(SDL_GPUDevice* device = nullptr, T* next = nullptr) {
        if (handle_ != nullptr) {
            ReleaseFunc(device_, handle_);
        }
        device_ = device;
        handle_ = next;
    }

    operator T*() const { return handle_; }

  private:
    SDL_GPUDevice* device_ = nullptr;
    T* handle_ = nullptr;
};

using SdlGpuShaderHandle = SdlGpuHandle<SDL_GPUShader, SDL_ReleaseGPUShader>;
using SdlGpuBufferHandle = SdlGpuHandle<SDL_GPUBuffer, SDL_ReleaseGPUBuffer>;
using SdlGpuTransferBufferHandle =
    SdlGpuHandle<SDL_GPUTransferBuffer, SDL_ReleaseGPUTransferBuffer>;
using SdlGpuGraphicsPipelineHandle =
    SdlGpuHandle<SDL_GPUGraphicsPipeline, SDL_ReleaseGPUGraphicsPipeline>;
using SdlGpuTextureHandle = SdlGpuHandle<SDL_GPUTexture, SDL_ReleaseGPUTexture>;
using SdlGpuSamplerHandle = SdlGpuHandle<SDL_GPUSampler, SDL_ReleaseGPUSampler>;

class EventWatchGuard {
  public:
    EventWatchGuard(SDL_EventFilter filter, void* data) : filter_(filter), data_(data) {
        if (!SDL_AddEventWatch(filter_, data_)) {
            throw std::runtime_error(std::format("SDL_AddEventWatch failed: {}", SDL_GetError()));
        }
    }
    ~EventWatchGuard() { SDL_RemoveEventWatch(filter_, data_); }

    EventWatchGuard(const EventWatchGuard&) = delete;
    EventWatchGuard& operator=(const EventWatchGuard&) = delete;

  private:
    SDL_EventFilter filter_;
    void* data_;
};

} // namespace panlid2
