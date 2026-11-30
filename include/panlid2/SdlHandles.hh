// todo this entire file should be in src not include.
// possible to resolve after we get the game loop out of main()

#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>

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
    auto operator=(const SdlContext&) -> SdlContext& = delete;
    SdlContext(SdlContext&&) = delete;
    auto operator=(SdlContext&&) -> SdlContext& = delete;

    explicit operator bool() const { return initialized_; }

  private:
    bool initialized_ = false;
};

class SdlGpuDeviceWindowClaim {
  public:
    SdlGpuDeviceWindowClaim(SDL_GPUDevice* device, SDL_Window* window)
        : initialized_(SDL_ClaimWindowForGPUDevice(device, window)), device_(device),
          window_(window) {}
    ~SdlGpuDeviceWindowClaim() {
        if (initialized_) {
            SDL_ReleaseWindowFromGPUDevice(device_, window_);
        }
    }

    SdlGpuDeviceWindowClaim(const SdlGpuDeviceWindowClaim&) = delete;
    auto operator=(const SdlGpuDeviceWindowClaim&) -> SdlGpuDeviceWindowClaim& = delete;
    SdlGpuDeviceWindowClaim(SdlGpuDeviceWindowClaim&&) = delete;
    auto operator=(SdlGpuDeviceWindowClaim&&) -> SdlGpuDeviceWindowClaim& = delete;

    explicit operator bool() const { return initialized_; }

  private:
    bool initialized_ = false;
    SDL_GPUDevice* device_;
    SDL_Window* window_;
};

template <typename T, auto DestroyFunc> class SdlHandle {
  public:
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

    operator T*() const { return handle_; }

  private:
    T* handle_ = nullptr;
};

using SdlWindowHandle = SdlHandle<SDL_Window, SDL_DestroyWindow>;
using SdlGpuDeviceHandle = SdlHandle<SDL_GPUDevice, SDL_DestroyGPUDevice>;

template <typename T, auto ReleaseFunc> class SdlGpuHandle {
  public:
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

} // namespace panlid2
