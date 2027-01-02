#pragma once

#include "panlid2/resources/ResourceKeys.hh"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <optional>

namespace panlid2 {

struct DrawInfo {
  private:
    static constexpr std::size_t kMaxFragUniformSize = 64;

  public:
    // Vertices starting from top-left going clockwise
    std::array<glm::vec2, 4> Quad{};
    std::array<glm::vec2, 4> Uv{
        glm::vec2{0.0F, 0.0F},
        glm::vec2{1.0F, 0.0F},
        glm::vec2{1.0F, 1.0F},
        glm::vec2{0.0F, 1.0F},
    };
    glm::vec4 Color{1.0F, 1.0F, 1.0F, 1.0F};
    std::optional<TextureKey> TexKey;
    std::optional<PipelineKey> CustomPipelineKey;

    alignas(16) std::array<std::byte, kMaxFragUniformSize> FragUniforms{};
    uint8_t FragUniformSize = 0;
    // Ensure the value is std140 aligned!!
    template <typename T>
        requires std::is_trivially_copyable_v<T>
    void SetFragUniforms(const T& value) {
        static_assert(sizeof(T) <= kMaxFragUniformSize);
        std::memcpy(FragUniforms.data(), &value, sizeof(T));
        FragUniformSize = sizeof(T);
    }
};

} // namespace panlid2
