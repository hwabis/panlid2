#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace panlid2 {

class AudioStore;
class PipelineStore;
class TextureStore;
class Scheduler;

template <typename Tag, typename T = size_t> class StrongKey {
  public:
    StrongKey() = default;

    [[nodiscard]] constexpr T GetValue() const noexcept { return key_; }
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return key_ != 0; }
    constexpr std::strong_ordering operator<=>(const StrongKey&) const = default;

  private:
    friend class AudioStore;
    friend class PipelineStore;
    friend class TextureStore;
    friend class Scheduler;

    constexpr explicit StrongKey(T key) noexcept : key_(key) {}
    T key_ = 0;
};

using AudioGroupKey = StrongKey<struct AudioGroupTag, uint32_t>;
using PipelineKey = StrongKey<struct PipelineTag>;
using SampleKey = StrongKey<struct SampleTag>;
using TextureKey = StrongKey<struct TextureTag>;
using ScheduledTaskKey = StrongKey<struct ScheduledTaskTag>;

} // namespace panlid2

template <typename Tag, typename T> struct std::hash<panlid2::StrongKey<Tag, T>> {
    std::size_t operator()(const panlid2::StrongKey<Tag, T>& k) const noexcept {
        return std::hash<T>{}(k.GetValue());
    }
};
