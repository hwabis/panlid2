#pragma once

#include "panlid2/Angle.hh"
#include "panlid2/DrawInfo.hh"
#include <optional>
#include <vector>

namespace panlid2 {

class Drawable {
  public:
    virtual ~Drawable() = default;

    glm::vec2 Position{};
    glm::vec2 Size{};
    glm::vec2 Scale{1.0F, 1.0F};
    Angle Rotation;
    glm::vec4 Color{1.0F, 1.0F, 1.0F, 1.0F};

    [[nodiscard]] bool IsLoaded() const { return isLoaded_; }

  protected:
    // todo pass dependency container
    virtual void Load() {}
    virtual void Update() {}
    // todo OnEvent (OnInput?)

    virtual std::optional<DrawInfo> CreateDrawInfo() { return std::nullopt; }

  private:
    friend class Container;

    virtual void loadTree();
    virtual void updateTree();
    virtual std::vector<DrawInfo> drawTree();

    // todo LoadComponentAsync.. might need this to be enum
    bool isLoaded_ = false;
};

} // namespace panlid2
