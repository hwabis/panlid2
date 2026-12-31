#pragma once

#include "RawInputEvents.hh"
#include "panlid2/IHostControl.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/input/InputEvents.hh"
#include "panlid2/input/KeyboardKey.hh"
#include "panlid2/input/MouseButton.hh"
#include <mutex>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

namespace panlid2 {

class InputManager : public Container {
  public:
    explicit InputManager(IHostControl* hostControl = nullptr) : hostControl_(hostControl) {}

    void EnqueueEvent(const RawInputEvent& e);

  protected:
    void Update() override;

  private:
    void collectHitChain(Drawable& node, glm::vec2 screenPos, std::vector<Drawable*>& out);
    Drawable* dispatchKeyDown(Drawable& node, const KeyEvent& e);

    void handleMouseMove(const RawMouseMove& e);
    void handleMouseButton(const RawMouseButton& e);
    void handleKey(const RawKey& e);
    void updateHover(std::span<Drawable*> cursorHitChain);
    void handleMouseLeave(const RawMouseLeave& e);
    void handleWindowResize(const RawWindowResize& e);

    void onDescendantRemoved(Drawable& removed) override;

    std::mutex mut_;
    std::vector<RawInputEvent> pending_;
    std::vector<RawInputEvent> draining_;

    std::vector<Drawable*> cursorHitChain_;
    std::optional<glm::vec2> mousePos_;
    std::unordered_map<MouseButton, Drawable*> mouseDownTargets_;
    std::unordered_map<KeyboardKey, Drawable*> keyDownTargets_;
    std::vector<Drawable*> hovered_;
    std::vector<Drawable*> hoverLost_;
    Drawable* hoverHandler_ = nullptr;

    IHostControl* hostControl_;
};

} // namespace panlid2
