#include "InputManager.hh"
#include "RawInputEvents.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/input/InputEvents.hh"
#include "panlid2/input/KeyboardKey.hh"
#include <algorithm>
#include <mutex>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace panlid2 {

namespace {

template <class... Ts> struct Overloaded : Ts... {
    using Ts::operator()...;
};

bool IsInside(const Drawable* node, const Drawable& ancestor) {
    for (; node != nullptr; node = node->GetParent()) {
        if (node == &ancestor) {
            return true;
        }
    }

    return false;
}

} // namespace

void InputManager::EnqueueEvent(const RawInputEvent& e) {
    std::scoped_lock lock{mut_};
    pending_.push_back(e);
}

void InputManager::Update() {
    draining_.clear();
    {
        std::scoped_lock lock{mut_};
        std::swap(pending_, draining_);
    }

    for (const auto& raw : draining_) {
        std::visit(Overloaded{[this](const RawMouseMove& e) { handleMouseMove(e); },
                              [this](const RawMouseButton& e) { handleMouseButton(e); },
                              [this](const RawKey& e) { handleKey(e); },
                              [this](const RawMouseLeave& e) { handleMouseLeave(e); },
                              [this](const RawWindowResize& e) { handleWindowResize(e); },
                              [this](const RawQuit&) {
                                  if (hostControl_) {
                                      hostControl_->RequestQuit();
                                  }
                              }},
                   raw);
    }
}

void InputManager::collectHitChain(Drawable& node, glm::vec2 screenPos,
                                   std::vector<Drawable*>& out) {
    if (auto* container = node.asContainer()) {
        for (Drawable* child : container->GetChildren() | std::views::reverse) {
            collectHitChain(*child, screenPos, out);
        }
    }

    if (node.Contains(screenPos)) {
        out.push_back(&node);
    }
}

Drawable* InputManager::dispatchKeyDown(Drawable& node, const KeyEvent& e) {
    if (Container* container = node.asContainer(); container != nullptr) {
        for (Drawable* child : container->GetChildren() | std::views::reverse) {
            if (Drawable* handled = dispatchKeyDown(*child, e); handled != nullptr) {
                return handled;
            }
        }
    }

    return node.OnKeyDown(e) ? &node : nullptr;
}

void InputManager::handleMouseMove(const RawMouseMove& e) {
    const glm::vec2 delta = mousePos_ ? (e.ScreenPos - *mousePos_) : glm::vec2{0.0F, 0.0F};
    mousePos_ = e.ScreenPos;

    cursorHitChain_.clear();
    collectHitChain(*this, *mousePos_, cursorHitChain_);

    const MouseMoveEvent event{
        .ScreenPos = *mousePos_,
        .Delta = delta,
    };

    for (Drawable* d : cursorHitChain_) {
        if (d->OnMouseMove(event)) {
            break;
        }
    }

    updateHover(cursorHitChain_);
}

void InputManager::handleMouseButton(const RawMouseButton& e) {
    mousePos_ = e.ScreenPos;

    const MouseButtonEvent event{
        .ScreenPos = *mousePos_,
        .Button = e.Button,
    };

    if (e.Down) {
        cursorHitChain_.clear();
        collectHitChain(*this, *mousePos_, cursorHitChain_);

        for (Drawable* d : cursorHitChain_) {
            if (d->OnMouseDown(event)) {
                mouseDownTargets_[e.Button] = d;
                break;
            }
        }
    } else {
        if (const auto it = mouseDownTargets_.find(e.Button); it != mouseDownTargets_.end()) {
            Drawable* target = it->second;
            mouseDownTargets_.erase(it);

            target->OnMouseUp(event);

            if (target->Contains(*mousePos_)) {
                target->OnClick(ClickEvent{
                    .ScreenPos = *mousePos_,
                    .Button = e.Button,
                });
            }
        }
    }
}

void InputManager::handleKey(const RawKey& e) {
    // todo document these keybinds somewhere
    if (e.Down && !e.Repeat && hostControl_ != nullptr && e.Key == KeyboardKey::F7 &&
        std::ranges::find(e.Modifiers, KeyModifiers::Ctrl) != e.Modifiers.end()) {
        if (std::ranges::find(e.Modifiers, KeyModifiers::Alt) != e.Modifiers.end()) {
            hostControl_->RequestToggleThreading();
        } else {
            hostControl_->RequestCycleFrameLimit();
        }
        return;
    }

    const KeyEvent event{
        .Key = e.Key,
        .Repeat = e.Repeat,
    };

    if (e.Down) {
        if (e.Repeat) {
            if (const auto it = keyDownTargets_.find(e.Key); it != keyDownTargets_.end()) {
                it->second->OnKeyDown(event);
            }
            return;
        }

        Drawable* d = dispatchKeyDown(*this, event);

        if (d != nullptr) {
            keyDownTargets_[e.Key] = d;
        }
    } else {
        if (const auto it = keyDownTargets_.find(e.Key); it != keyDownTargets_.end()) {
            it->second->OnKeyUp(event);
            keyDownTargets_.erase(it);
        }
    }
}

void InputManager::updateHover(std::span<Drawable*> cursorHitChain) {
    Drawable* lastHandler = hoverHandler_;
    hoverHandler_ = nullptr;

    std::swap(hoverLost_, hovered_);
    hovered_.clear();

    if (mousePos_.has_value()) {
        const HoverEvent event{
            .ScreenPos = *mousePos_,
        };

        for (Drawable* d : cursorHitChain) {
            hovered_.push_back(d);
            std::erase(hoverLost_, d);

            if (d->isHovered_) {
                if (d == lastHandler) {
                    hoverHandler_ = d;
                    break;
                }
                continue;
            }

            d->isHovered_ = true;

            if (d->OnHover(event)) {
                hoverHandler_ = d;
                break;
            }
        }
    }

    for (Drawable* d : hoverLost_) {
        d->isHovered_ = false;
        d->OnHoverLost();
    }
}

void InputManager::handleMouseLeave(const RawMouseLeave& /*e*/) {
    mousePos_ = std::nullopt;
    cursorHitChain_.clear();
    updateHover(cursorHitChain_);
}

void InputManager::handleWindowResize(const RawWindowResize& e) { Size = e.NewDimension; }

void InputManager::onDescendantRemoved(Drawable& removed) {
    const auto isRemoved = [&](const auto& entry) { return IsInside(entry.second, removed); };
    const auto isRemovedVec = [&](const auto& entry) { return IsInside(entry, removed); };

    std::erase_if(mouseDownTargets_, isRemoved);
    std::erase_if(keyDownTargets_, isRemoved);
    std::erase_if(hovered_, isRemovedVec);

    if (IsInside(hoverHandler_, removed)) {
        hoverHandler_ = nullptr;
    }
}

} // namespace panlid2
