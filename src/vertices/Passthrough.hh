#pragma once

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_stdinc.h>
#include <array>
#include <cstddef>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2::vertices {

struct PassthroughVertex {
    glm::vec2 TopLeft{};
    glm::vec4 ColorRgba{};

    static constexpr auto GetAttributes(Uint32 slot = 0, Uint32 baseLocation = 0) {
        return std::array<SDL_GPUVertexAttribute, 2>{
            SDL_GPUVertexAttribute{
                .location = baseLocation + 0,
                .buffer_slot = slot,
                .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2,
                .offset = static_cast<Uint32>(offsetof(PassthroughVertex, TopLeft)),
            },
            SDL_GPUVertexAttribute{
                .location = baseLocation + 1,
                .buffer_slot = slot,
                .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
                .offset = static_cast<Uint32>(offsetof(PassthroughVertex, ColorRgba)),
            },
        };
    }

    static constexpr SDL_GPUVertexBufferDescription
    GetBufferDesc(Uint32 slot = 0,
                  SDL_GPUVertexInputRate inputRate = SDL_GPU_VERTEXINPUTRATE_VERTEX) {
        return {
            .slot = slot,
            .pitch = sizeof(PassthroughVertex),
            .input_rate = inputRate,
            .instance_step_rate = 0,
        };
    }

    // todo figure out SDL_GPU_VERTEXINPUTRATE_INSTANCE
};

} // namespace panlid2::vertices
