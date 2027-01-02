#pragma once

#include <format>
#include <stdexcept>
#include <type_traits>
#include <typeindex>
#include <unordered_map>

namespace panlid2 {

class DependencyContainer {
  public:
    explicit DependencyContainer(const DependencyContainer* parent = nullptr) : parent_(parent) {}

    template <typename T> void Cache(std::type_identity_t<T>& dep) { deps_[typeid(T)] = &dep; }

    template <typename T> [[nodiscard]] T& Get() const {
        for (const DependencyContainer* current = this; current != nullptr;
             current = current->parent_) {
            if (auto it = current->deps_.find(typeid(T)); it != current->deps_.end()) {
                return *static_cast<T*>(it->second);
            }
        }

        throw std::runtime_error(std::format("Missing dependency: {}", typeid(T).name()));
    }

  private:
    const DependencyContainer* parent_;
    std::unordered_map<std::type_index, void*> deps_;
};

} // namespace panlid2
