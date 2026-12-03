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
        if (isLoaded_) {
            child->LoadTree();
        }

        auto* ret = child.get();
        children_.push_back(std::move(child));
        return ret;
    }

    void LoadTree() override;
    void UpdateTree() override;
    std::vector<DrawInfo> DrawTree() override;

  private:
    std::vector<std::unique_ptr<Drawable>> children_;
};

} // namespace panlid2
