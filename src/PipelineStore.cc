#include "PipelineStore.hh"
#include "SdlHandles.hh"
#include "Vertex.spv.h"
#include "panlid2/pipelines/PassthroughPipeline.hh"
#include "panlid2/pipelines/PipelineDescription.hh"
#include "panlid2/pipelines/RoundedBoxPipeline.hh"
#include "panlid2/pipelines/Vertex.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_stdinc.h>
#include <cstdio>
#include <format>
#include <mutex>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace panlid2 {

namespace {

SdlGpuShaderHandle LoadShader(SDL_GPUDevice* device, std::span<const uint8_t> bytecode,
                              const char* entrypoint, SDL_GPUShaderStage stage, Uint32 numSamplers,
                              Uint32 numUniformBuffers) {
    SDL_GPUShaderCreateInfo shaderInfo{
        .code_size = bytecode.size(),
        .code = bytecode.data(),
        .entrypoint = entrypoint,
        .format = SDL_GPU_SHADERFORMAT_SPIRV,
        .stage = stage,
        .num_samplers = numSamplers,
        .num_uniform_buffers = numUniformBuffers,
    };

    SdlGpuShaderHandle shader{device, SDL_CreateGPUShader(device, &shaderInfo)};
    if (shader == nullptr) {
        throw std::runtime_error(std::format(
            "Failed to load {} shader: {}",
            stage == SDL_GPU_SHADERSTAGE_VERTEX ? "vertex" : "fragment", SDL_GetError()));
    }

    return shader;
}

SdlGpuShaderHandle LoadVertexShader(SDL_GPUDevice* device) {
    // ViewUniforms bound at slot 0
    return LoadShader(device, Vertex_spv, "VertMain", SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
}

SdlGpuShaderHandle LoadFragmentShader(SDL_GPUDevice* device,
                                      const PipelineDescription& description) {
    const Uint32 numSamplers = description.UsesFragTexture ? 1U : 0U;
    const Uint32 numUniformBuffers = description.UsesFragUniforms ? 1U : 0U;
    return LoadShader(device, description.FragShaderBytecode, description.FragFuncName.c_str(),
                      SDL_GPU_SHADERSTAGE_FRAGMENT, numSamplers, numUniformBuffers);
}

std::vector<SDL_GPUVertexAttribute> ToSdl(std::span<const VertexAttribute> attributes) {
    std::vector<SDL_GPUVertexAttribute> ret;

    for (const auto& a : attributes) {
        SDL_GPUVertexElementFormat format;
        switch (a.Format) {
        case VertexFormat::Float:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
            break;
        case VertexFormat::Float2:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            break;
        case VertexFormat::Float3:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            break;
        case VertexFormat::Float4:
            format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
            break;
        }

        ret.push_back({
            .location = static_cast<Uint32>(a.Location),
            .buffer_slot = 0,
            .format = format,
            .offset = static_cast<Uint32>(a.Offset),
        });
    }

    return ret;
}

} // namespace

PipelineStore::PipelineStore(SDL_GPUDevice* device, SDL_GPUTextureFormat defaultColorFormat)
    : device_(device), defaultColorFormat_(defaultColorFormat),
      passthroughKey_(Get(GetPassthroughPipeline())), roundedBoxKey_(Get(GetRoundedBoxPipeline())) {
}

PipelineKey PipelineStore::Get(const PipelineDescription& description) {
    std::scoped_lock lock{descriptionsMut_};

    if (!description.Name.empty()) {
        if (const auto it = cachedKeys_.find(description.Name); it != cachedKeys_.end()) {
            return it->second;
        }
    }

    descriptions_.push_back(description);
    const PipelineKey key{descriptions_.size() - 1};

    if (!description.Name.empty()) {
        cachedKeys_.emplace(description.Name, key);
    }

    return key;
}

void PipelineStore::BuildPendingPipelines() {
    std::vector<PipelineDescription> pending;
    {
        std::scoped_lock lock{descriptionsMut_};

        for (size_t i = built_.size(); i < descriptions_.size(); ++i) {
            pending.push_back(descriptions_[i]);
        }
    }

    for (const auto& description : pending) {
        SdlGpuShaderHandle vert = LoadVertexShader(device_);
        SdlGpuShaderHandle frag = LoadFragmentShader(device_, description);

        SDL_GPUColorTargetDescription colorTarget{
            .format = defaultColorFormat_,
            .blend_state =
                {
                    .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
                    .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                    .color_blend_op = SDL_GPU_BLENDOP_ADD,
                    .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
                    .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
                    .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
                    .enable_blend = true,
                },
        };
        SDL_GPUVertexBufferDescription bufferDesc{
            .pitch = static_cast<Uint32>(sizeof(Vertex)),
            .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
        };

        auto attrs = ToSdl(Vertex::GetAttributes());

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{
            .vertex_shader = vert,
            .fragment_shader = frag,
            .vertex_input_state{
                .vertex_buffer_descriptions = &bufferDesc,
                .num_vertex_buffers = 1,
                .vertex_attributes = attrs.data(),
                .num_vertex_attributes = static_cast<Uint32>(Vertex::GetAttributes().size()),
            },
            .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
            .target_info{
                .color_target_descriptions = &colorTarget,
                .num_color_targets = 1,
            },
        };

        SdlGpuGraphicsPipelineHandle pipeline = {
            device_, SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo)};
        if (pipeline == nullptr) {
            throw std::runtime_error(
                std::format("Failed to create graphics pipeline: {}", SDL_GetError()));
        }

        SDL_GPUBufferCreateInfo gpuBufferInfo{
            .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
            .size = kMaxVertexBufferSize,
        };
        SdlGpuBufferHandle vertexBuffer{device_, SDL_CreateGPUBuffer(device_, &gpuBufferInfo)};
        if (vertexBuffer == nullptr) {
            throw std::runtime_error(
                std::format("Failed to create vertex buffer: {}", SDL_GetError()));
        }

        SDL_GPUTransferBufferCreateInfo transferInfo{
            .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
            .size = kMaxVertexBufferSize,
        };
        SdlGpuTransferBufferHandle transferBuffer{
            device_, SDL_CreateGPUTransferBuffer(device_, &transferInfo)};
        if (transferBuffer == nullptr) {
            throw std::runtime_error(
                std::format("Failed to create transfer buffer: {}", SDL_GetError()));
        }

        built_.push_back({
            .Pipeline = std::move(pipeline),
            .VertexBuffer = std::move(vertexBuffer),
            .TransferBuffer = std::move(transferBuffer),
            .Desc = description,
        });
    }
}

const GpuPipeline* PipelineStore::Resolve(PipelineKey key) const {
    if (key.GetValue() >= built_.size()) {
        return nullptr;
    }

    return &built_[key.GetValue()];
}

} // namespace panlid2
