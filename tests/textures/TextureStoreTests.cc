#include "TextureStore.hh"
#include "panlid2/textures/Texture.hh"
#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

using namespace panlid2;

// TextureStore::Get doesn't use GPU device, so nullptr device is fine here

TEST_CASE("TextureStore::Get loads a PNG with its pixel size", "[TextureStore]") {
    TextureStore store{nullptr};

    const Texture tex = store.Get("assets/textures/pixel4x2.png");

    CHECK(tex.PixelSize == glm::ivec2{4, 2});
    CHECK(tex.UvRect == glm::vec4{0.0F, 0.0F, 1.0F, 1.0F});
    CHECK(tex.Key->GetValue() > 1); // 0 is white, 1 is magenta
}

TEST_CASE("TextureStore::Get returns the magenta placeholder for a missing file",
          "[TextureStore]") {
    TextureStore store{nullptr};

    const Texture tex = store.Get("assets/textures/does_not_exist.png");

    CHECK(tex.Key->GetValue() == 1);
    CHECK(tex.PixelSize == glm::ivec2{1, 1});
}

TEST_CASE("TextureStore::Get caches by path", "[TextureStore]") {
    TextureStore store{nullptr};

    const Texture a = store.Get("assets/textures/pixel4x2.png");
    const Texture b = store.Get("assets/textures/pixel4x2.png");
    const Texture missing1 = store.Get("assets/textures/nope.png");
    const Texture missing2 = store.Get("assets/textures/nope.png");

    CHECK(a.Key == b.Key);
    CHECK(missing1.Key == missing2.Key);
    CHECK(a.Key != missing1.Key);
}

TEST_CASE("TextureStore creates a texture from RGBA pixels", "[TextureStore]") {
    TextureStore store{nullptr};
    const std::vector<std::uint8_t> pixels(size_t{4} * 2 * 4, 255); // 4x2 RGBA

    const Texture tex = store.Create(pixels, {4, 2});

    CHECK(tex.PixelSize == glm::ivec2{4, 2});
    CHECK(tex.UvRect == glm::vec4{0.0F, 0.0F, 1.0F, 1.0F});
    CHECK(tex.Key->GetValue() > 1);
}

TEST_CASE("Creating from pixels is not cached: each call is a new texture", "[TextureStore]") {
    TextureStore store{nullptr};
    const std::vector<uint8_t> pixels(size_t{2} * 2 * 4, 255); // 2x2 RGBA

    const Texture a = store.Create(pixels, {2, 2});
    const Texture b = store.Create(pixels, {2, 2});

    CHECK(a.Key != b.Key);
}

TEST_CASE("Creating from pixels with the wrong byte count gives the magenta placeholder",
          "[TextureStore]") {
    TextureStore store{nullptr};
    const std::vector<uint8_t> pixels(10, 0);

    const Texture tex = store.Create(pixels, {4, 2});

    CHECK(tex.Key->GetValue() == 1);
    CHECK(tex.PixelSize == glm::ivec2{1, 1});
}

TEST_CASE("Creating from pixels with a non-positive size gives the magenta placeholder",
          "[TextureStore]") {
    TextureStore store{nullptr};
    const std::vector<uint8_t> none;

    CHECK(store.Create(none, {0, 4}).Key->GetValue() == 1);
    CHECK(store.Create(none, {4, -1}).Key->GetValue() == 1);
}
