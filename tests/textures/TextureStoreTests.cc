#include "TextureStore.hh"
#include "panlid2/textures/Texture.hh"
#include <catch2/catch_test_macros.hpp>
#include <glm/glm.hpp>

using namespace panlid2;

// TextureStore::Get doesn't use GPU device, so nullptr device is fine here

TEST_CASE("TextureStore::Get loads a PNG with its pixel size", "[TextureStore]") {
    TextureStore store{nullptr};

    const Texture tex = store.Get("assets/textures/pixel4x2.png");

    CHECK(tex.PixelSize == glm::ivec2{4, 2});
    CHECK(tex.UvRect == glm::vec4{0.0F, 0.0F, 1.0F, 1.0F});
    CHECK(tex.Key.Key > 1); // 0 is white, 1 is magenta
}

TEST_CASE("TextureStore::Get returns the magenta placeholder for a missing file",
          "[TextureStore]") {
    TextureStore store{nullptr};

    const Texture tex = store.Get("assets/textures/does_not_exist.png");

    CHECK(tex.Key.Key == 1);
    CHECK(tex.PixelSize == glm::ivec2{1, 1});
}

TEST_CASE("TextureStore::Get caches by path", "[TextureStore]") {
    TextureStore store{nullptr};

    const Texture a = store.Get("assets/textures/pixel4x2.png");
    const Texture b = store.Get("assets/textures/pixel4x2.png");
    const Texture missing1 = store.Get("assets/textures/nope.png");
    const Texture missing2 = store.Get("assets/textures/nope.png");

    CHECK(a.Key.Key == b.Key.Key);
    CHECK(missing1.Key.Key == missing2.Key.Key);
    CHECK(a.Key.Key != missing1.Key.Key);
}
