#pragma once

#include "panlid2/allocation/DependencyContainer.hh"
#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include <array>
#include <glm/glm.hpp>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace panlid2 {

class Container;

class Drawable {
  public:
    virtual ~Drawable() = default;

    // todo if we do some invalidation thing for GetMatrix and GetScreenSpaceDrawQuad later,
    // these need to be get/set
    glm::vec2 Position{};
    glm::vec2 Size{}; // Units (absolute size or parent-relative) depends on axes sizing types
    glm::vec2 Scale{1.0F, 1.0F};
    Angle Rotation;
    glm::vec2 Shear{0.0F, 0.0F};
    glm::vec4 Color{1.0F, 1.0F, 1.0F, 1.0F};

    panlid2::Anchor Anchor = Anchor::TopLeft;
    panlid2::Anchor Origin = Anchor::TopLeft;

    SizingMode XSizing = SizingMode::Absolute;
    SizingMode YSizing = SizingMode::Absolute;

    [[nodiscard]] bool IsLoaded() const { return isLoaded_; }
    [[nodiscard]] Container* GetParent() { return parent_; }
    [[nodiscard]] const Container* GetParent() const { return parent_; }

    [[nodiscard]] glm::vec2 ToScreenSpace(glm::vec2 localPos = {0.0F, 0.0F}) const;
    [[nodiscard]] std::optional<glm::vec2> ToLocalSpace(glm::vec2 screenPos) const;
    [[nodiscard]] glm::mat3 GetLocalMatrix() const;
    [[nodiscard]] glm::mat3 GetWorldMatrix() const;
    [[nodiscard]] std::array<glm::vec2, 4> GetScreenSpaceDrawQuad() const;

    [[nodiscard]] virtual bool Contains(glm::vec2 screenPos) const;
    [[nodiscard]] virtual glm::vec2 GetDrawSize() const;

    // Gets draw size knowing that axes sizing cannot be Auto
    [[nodiscard]] glm::vec2 GetBaseDrawSize() const;

    [[nodiscard]] IFrameBasedClock* GetClock() const;
    // Sets clock for this and all descendents without their own override
    void SetClock(std::shared_ptr<IFrameBasedClock> clock) { clock_ = std::move(clock); }

    void Destroy();

  protected:
    virtual void Load(const DependencyContainer& /*deps*/) {}
    virtual void Update() {}
    // todo OnEvent (OnInput?)
    // todo LoadComplete

    [[nodiscard]] virtual std::optional<DrawInfo> CreateDrawInfo() const { return std::nullopt; }

  private:
    friend class Container;

    virtual void loadTree(const DependencyContainer& deps);
    virtual void updateTree();
    virtual void drawTree(std::vector<DrawInfo>& total);

    // todo LoadComponentAsync.. might need this to be enum
    bool isLoaded_ = false;
    bool isPendingRemoval_ = false;
    Container* parent_ = nullptr;

    std::shared_ptr<IFrameBasedClock> clock_;
};

} // namespace panlid2
