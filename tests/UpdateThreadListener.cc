#include "panlid2/threading/ThreadSafety.hh"
#include <catch2/interfaces/catch_interfaces_reporter.hpp>
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>
#include <optional>

namespace {

class UpdateThreadListener : public Catch::EventListenerBase {
  public:
    using EventListenerBase::EventListenerBase;

    void testCaseStarting(Catch::TestCaseInfo const& /*testInfo*/) override { scope_.emplace(); }
    void testCaseEnded(Catch::TestCaseStats const& /*testCaseStats*/) override { scope_.reset(); }

  private:
    std::optional<panlid2::UpdateThreadScope> scope_;
};

} // namespace

CATCH_REGISTER_LISTENER(UpdateThreadListener)
