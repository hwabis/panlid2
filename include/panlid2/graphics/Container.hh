#pragma once

#include "panlid2/graphics/DrawInfo.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/graphics/transforms/Transformable.hh"
#include "panlid2/resources/DependencyContainer.hh"
#include "panlid2/resources/ResourceKeys.hh"
#include "panlid2/threading/ThreadSafety.hh"
#include <concepts>
#include <cstddef>
#include <cstdio>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <vector>

namespace panlid2 {

class InputManager;

class Container : public Drawable {
  public:
    template <std::derived_from<Drawable> T, typename... Args> T& Add(Args&&... args) {
        return Add(std::make_unique<T>(std::forward<Args>(args)...));
    }

    template <std::derived_from<Drawable> T, std::invocable<T&> Configure>
    T& Add(Configure&& configure) {
        auto child = std::make_unique<T>();

        // Set parent early in case Configure calls methods that rely on parent
        child->parent_ = this;

        configure(*child);
        return Add(std::move(child));
    }

    template <std::derived_from<Drawable> T> T& Add(std::unique_ptr<T> child) {
        if (isLoaded_) {
            EnsureUpdateThread();
        }

        if (child == nullptr) {
            throw std::runtime_error("Cannot add nullptr child to Container");
        }

        child->parent_ = this;

        if (isLoaded_) {
            child->loadTree(*childDeps_);
        }

        T& ret = *child;
        children_.push_back(std::move(child));
        return ret;
    }

    bool Remove(Drawable& child);
    void Clear();

    [[nodiscard]] auto GetChildren() const {
        return children_ |
               std::views::filter([](const auto& ptr) { return !ptr->isPendingRemoval_; }) |
               std::views::transform([](const auto& ptr) -> Drawable* { return ptr.get(); });
    }
    [[nodiscard]] size_t GetChildrenCount() const {
        return static_cast<size_t>(std::ranges::distance(GetChildren()));
    }

  protected:
    virtual void ConfigureChildDependencies(DependencyContainer& /*scope*/) {}
    [[nodiscard]] float GetAutoSizeOnAxis(int axis) const override;

  private:
    friend class GameHost;
    friend class UpdateThread;
    friend class InputManager;
    friend struct TestAccess;

    void loadTree(const DependencyContainer& deps) override;
    void updateTree() override;
    void drawTree(std::vector<DrawInfo>& total, const glm::mat3& parentWorld,
                  glm::vec2 parentDrawSize) override;

    [[nodiscard]] Container* asContainer() override { return this; }
    virtual void onDescendantRemoved(Drawable& /*removed*/) {}

    std::vector<std::unique_ptr<Drawable>> children_;
    bool hasPendingRemovals_ = false;

    // is nullopt until loadTree
    std::optional<DependencyContainer> childDeps_;
};

} // namespace panlid2
