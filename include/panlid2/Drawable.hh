#pragma once

#include <concepts>
#include <memory>
#include <vector>

namespace panlid2 {

class Drawable {
  public:
    virtual ~Drawable() = default;

    template <std::derived_from<Drawable> T, typename... Args> T* Add(Args&&... args) {
        return Add(std::make_unique<T>(std::forward<Args>(args)...));
    }
    template <std::derived_from<Drawable> T> T* Add(std::unique_ptr<T> drawable) {
        auto* ret = drawable.get();
        children_.push_back(std::move(drawable));
        return ret;
    }

  protected:
    virtual void OnLoad() {}
    virtual void OnUpdate() {}
    // todo OnDraw, OnEvent (OnInput?)

  private:
    friend class Game;

    void update();

    std::vector<std::unique_ptr<Drawable>> children_;
};

} // namespace panlid2
