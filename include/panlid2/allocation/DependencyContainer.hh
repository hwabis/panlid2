#pragma once

#include <cstdio>
#include <print>
#include <stdexcept>
#include <type_traits>
#include <typeindex>
#include <unordered_map>

namespace panlid2 {

class DependencyContainer {
  public:
    explicit DependencyContainer(const DependencyContainer* parent = nullptr) : parent_(parent) {}

    template <typename T> void Cache(std::type_identity_t<T>* dep) { deps_[typeid(T)] = dep; }

    template <typename T> [[nodiscard]] T* GetOptional() const {
        if (auto it = deps_.find(typeid(T)); it != deps_.end()) {
            return static_cast<T*>(it->second);
        }

        return parent_ != nullptr ? parent_->GetOptional<T>() : nullptr;
    }

    template <typename T> [[nodiscard]] T& Get() const {
        T* dep = GetOptional<T>();

        if (dep == nullptr) {
            std::println(stderr, "Missing dependency: {}", typeid(T).name());
            throw std::runtime_error("");
        }

        return *dep;
    }

  private:
    const DependencyContainer* parent_;
    std::unordered_map<std::type_index, void*> deps_;
};

} // namespace panlid2
