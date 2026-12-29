#include "panlid2/threading/ThreadSafety.hh"
#include <stdexcept>

namespace panlid2 {

namespace {

thread_local bool isUpdateThread = false;

} // namespace

UpdateThreadScope::UpdateThreadScope() : previous_(isUpdateThread) { isUpdateThread = true; }

UpdateThreadScope::~UpdateThreadScope() { isUpdateThread = previous_; }

void EnsureUpdateThread() {
    if (!isUpdateThread) {
        throw std::runtime_error("Operation must be performed on the update thread. "
                                 "Use Scheduler::Add to run this safely on the update thread.");
    }
}

} // namespace panlid2
