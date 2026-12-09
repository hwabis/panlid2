#pragma once

#include <array>
#include <atomic>
#include <concepts>

namespace panlid2 {

template <std::default_initializable T> class TripleBuffer {
  public:
    /// @return nullptr if nothing new was published since the last Read.
    /// The returned pointer stays valid until the next Read that returns non-null
    T* Read() {
        int mailbox = mailbox_.load();
        while ((mailbox & kFresh) != 0) {
            if (mailbox_.compare_exchange_weak(mailbox, readIdx_)) {
                readIdx_ = mailbox & kIndexMask;
                return &buffers_[readIdx_];
            }
        }
        return nullptr;
    }

    T& GetForWrite() { return buffers_[writeIdx_]; }

    void Publish() { writeIdx_ = mailbox_.exchange(writeIdx_ | kFresh) & kIndexMask; }

  private:
    static constexpr int kIndexMask = 3; // low two bits: which slot
    static constexpr int kFresh = 4;     // next bit: "new frame waiting"

    std::array<T, 3> buffers_;

    int readIdx_ = 0;
    int writeIdx_ = 1;
    std::atomic<int> mailbox_ = 2;
};

} // namespace panlid2
