#pragma once

#include "panlid2/DrawInfo.hh"
#include "panlid2/Drawable.hh"
#include <concepts>
#include <memory>
#include <vector>

namespace panlid2 {

class Container : public Drawable {
  public:
    template <std::derived_from<Drawable> T, typename... Args> T* Add(Args&&... args) {
        return Add(std::make_unique<T>(std::forward<Args>(args)...));
    }

    template <std::derived_from<Drawable> T> T* Add(std::unique_ptr<T> child) {
        child->parent_ = this;

        if (isLoaded_) {
            child->loadTree();
        }

        auto* ret = child.get();
        children_.push_back(std::move(child));
        return ret;
    }

    bool Remove(Drawable* child);
    void Clear();

  private:
    friend class GameHost;

    void loadTree() override;
    void updateTree() override;
    std::vector<DrawInfo> drawTree() override;

    std::vector<std::unique_ptr<Drawable>> children_;
    bool hasPendingRemovals_ = false;
};

} // namespace panlid2
