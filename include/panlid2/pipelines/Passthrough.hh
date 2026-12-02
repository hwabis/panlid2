#pragma once

#include "panlid2/PipelineDescription.hh"
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_stdinc.h>
#include <array>
#include <cstddef>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace panlid2::pipelines {

// todo oop-ify all this?

struct PassthroughVertex {
    glm::vec2 TopLeft;
    glm::vec4 ColorRgba;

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
};

struct PassthroughUniform {
    glm::vec2 WindowSize;
};

PipelineDescription GetPassthroughPipeline() {
    return {.SpvVertFragPath = "./Passthrough.spv",
            .SizeofVertex = sizeof(PassthroughVertex),
            .VertexAttributes =
                {
                    {.Location = 0,
                     .Format = VertexFormat::Float2,
                     .Offset = offsetof(PassthroughVertex, TopLeft)},
                    {.Location = 1,
                     .Format = VertexFormat::Float4,
                     .Offset = offsetof(PassthroughVertex, ColorRgba)},
                },
            .SizeofVertUniforms = {sizeof(PassthroughUniform)}};
}

} // namespace panlid2::pipelines
