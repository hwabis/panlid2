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

    // todo private these, friend to host
    void Update();
    std::vector<DrawInfo> Draw();
    // todo remove
    void Load() { OnLoad(); }

    template <std::derived_from<Drawable> T, typename... Args> T* Add(Args&&... args) {
        return Add(std::make_unique<T>(std::forward<Args>(args)...));
    }
    template <std::derived_from<Drawable> T> T* Add(std::unique_ptr<T> drawable) {
        // todo remove (to somewhere async)
        drawable->OnLoad();

        auto* ret = drawable.get();
        children_.push_back(std::move(drawable));
        return ret;
    }

  protected:
    virtual void OnLoad() {}
    virtual void OnUpdate() {}
    virtual std::optional<DrawInfo> OnDraw() { return std::nullopt; }
    // todo OnEvent (OnInput?)

  private:
    std::vector<std::unique_ptr<Drawable>> children_;
};

} // namespace panlid2
