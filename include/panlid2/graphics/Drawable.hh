#pragma once

#include "panlid2/graphics/Anchor.hh"
#include "panlid2/graphics/Angle.hh"
#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/SizingMode.hh"
#include "panlid2/graphics/transforms/Easing.hh"
#include "panlid2/graphics/transforms/Transformable.hh"
#include "panlid2/input/InputEvents.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/threading/Scheduler.hh"
#include "panlid2/timing/IFrameBasedClock.hh"
#include <glm/glm.hpp>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace panlid2 {

class Container;
class InputManager;

class Drawable : public Transformable {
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
    void Destroy();

    [[nodiscard]] glm::vec2 ToScreenSpace(glm::vec2 localPos = {0.0F, 0.0F}) const;
    [[nodiscard]] std::optional<glm::vec2> ToLocalSpace(glm::vec2 screenPos) const;

    [[nodiscard]] glm::vec2 GetDrawSize() const;
    [[nodiscard]] glm::mat3 GetLocalMatrix() const;
    [[nodiscard]] glm::mat3 GetWorldMatrix() const;

    [[nodiscard]] bool IsHovered() const { return isHovered_; }
    [[nodiscard]] virtual bool Contains(glm::vec2 screenPos) const;

    [[nodiscard]] IFrameBasedClock* GetClock() const;
    // Sets clock for this and all descendents without their own override
    void SetClock(std::shared_ptr<IFrameBasedClock> clock) { clock_ = std::move(clock); }

    [[nodiscard]] Scheduler& GetScheduler() { return scheduler_; }

    virtual bool OnMouseMove(const MouseMoveEvent& /*e*/) { return false; }
    virtual bool OnHover(const HoverEvent& /*e*/) { return false; }
    virtual void OnHoverLost() {}
    virtual bool OnMouseDown(const MouseButtonEvent& /*e*/) { return false; }
    virtual void OnMouseUp(const MouseButtonEvent& /*e*/) {}
    virtual bool OnClick(const ClickEvent& /*e*/) { return false; }
    virtual bool OnKeyDown(const KeyEvent& /*e*/) { return false; }
    virtual void OnKeyUp(const KeyEvent& /*e*/) {}

  protected:
    virtual void Load(const DependencyContainer& /*deps*/) {}
    // todo LoadComplete
    virtual void Update() {}
    virtual void AddDrawInfo(std::vector<DrawInfo>& /*total*/, const glm::mat3& /*world*/,
                             glm::vec2 /*drawSize*/) const {}
    [[nodiscard]] virtual float GetAutoSizeOnAxis(int axis) const; // axis 0 = x, 1 = y

    [[nodiscard]] bool RequiresUpdateThread() const override { return isLoaded_; }

  private:
    friend class Container;
    friend class InputManager;

    [[nodiscard]] glm::mat3 getLocalMatrix(glm::vec2 parentDrawSize, glm::vec2 drawSize) const;
    [[nodiscard]] float getDrawSizeOnAxis(int axis) const; // axis 0 = x, 1 = y

    virtual void loadTree(const DependencyContainer& deps);
    virtual void updateTree();
    virtual void drawTree(std::vector<DrawInfo>& total, const glm::mat3& parentWorld,
                          glm::vec2 parentDrawSize);

    [[nodiscard]] virtual Container* asContainer() { return nullptr; }

    // todo LoadComponentAsync.. might need this to be enum
    bool isLoaded_ = false;
    bool isPendingRemoval_ = false;
    Container* parent_ = nullptr;
    bool isHovered_ = false;

    std::shared_ptr<IFrameBasedClock> clock_;
    Scheduler scheduler_;
};

} // namespace panlid2
