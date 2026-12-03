#pragma once

#include "panlid2/DrawInfo.hh"
#include <concepts>
#include <memory>
#include <optional>
#include <vector>

namespace panlid2 {

class Drawable {
  public:
    virtual ~Drawable() = default;

    template <std::derived_from<Drawable> T, typename... Args> T* Add(Args&&... args) {
        return Add(std::make_unique<T>(std::forward<Args>(args)...));
    }
    template <std::derived_from<Drawable> T> T* Add(std::unique_ptr<T> child) {
        if (isLoaded_) {
            child->load();
        }

        auto* ret = child.get();
        children_.push_back(std::move(child));
        return ret;
    }

    [[nodiscard]] bool IsLoaded() const { return isLoaded_; }

  protected:
    // todo pass dependency container
    virtual void Load() {}
    virtual void Update() {}
    // todo OnEvent (OnInput?)

    // todo after container split, not optional
    virtual std::optional<DrawInfo> CreateDrawInfo() { return std::nullopt; }

  private:
    friend class GameHost;
    void load();
    void update();
    std::vector<DrawInfo> draw();

    std::vector<std::unique_ptr<Drawable>> children_;
    // todo LoadComponentAsync.. might need this to be enum
    bool isLoaded_ = false;
};

} // namespace panlid2
