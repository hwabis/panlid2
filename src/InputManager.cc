#include "InputManager.hh"
#include "panlid2/graphics/Container.hh"
#include "panlid2/graphics/Drawable.hh"
#include "panlid2/input/InputEvents.hh"
#include "panlid2/input/RawInputEvents.hh"
#include <mutex>
#include <ranges>
#include <utility>
#include <variant>
#include <vector>

namespace panlid2 {

namespace {

template <class... Ts> struct Overloaded : Ts... {
    using Ts::operator()...;
};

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
        std::visit(Overloaded{
                       [this](const RawMouseMove& e) { handleMouseMove(e); },
                       [this](const RawMouseButton& e) { handleMouseButton(e); },
                       [this](const RawKey& e) { handleKey(e); },
                   },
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

    hitChain_.clear();
    collectHitChain(*this, *mousePos_, hitChain_);

    const MouseMoveEvent event{
        .ScreenPos = *mousePos_,
        .Delta = delta,
    };

    for (Drawable* d : hitChain_) {
        if (d->OnMouseMove(event)) {
            break;
        }
    }
}

void InputManager::handleMouseButton(const RawMouseButton& e) {
    mousePos_ = e.ScreenPos;

    const MouseButtonEvent event{
        .ScreenPos = *mousePos_,
        .Button = e.Button,
    };

    if (e.Down) {
        hitChain_.clear();
        collectHitChain(*this, *mousePos_, hitChain_);

        for (Drawable* d : hitChain_) {
            if (d->OnMouseDown(event)) {
                mouseDownTargets_[e.Button] = d;
                break;
            }
        }
    } else {
        if (const auto it = mouseDownTargets_.find(e.Button); it != mouseDownTargets_.end()) {
            it->second->OnMouseUp(event);
            mouseDownTargets_.erase(it);
        }
    }
}

void InputManager::handleKey(const RawKey& e) {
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

void InputManager::onDescendantRemoved(Drawable& removed) {
    const auto isRemoved = [&](const auto& entry) {
        const Drawable* target = entry.second;

        for (; target != nullptr; target = target->GetParent()) {
            if (target == &removed) {
                return true;
            }
        }

        return false;
    };

    std::erase_if(mouseDownTargets_, isRemoved);
    std::erase_if(keyDownTargets_, isRemoved);
}

} // namespace panlid2
