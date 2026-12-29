#pragma once

namespace panlid2 {

class UpdateThreadScope {
  public:
    UpdateThreadScope();
    ~UpdateThreadScope();

    UpdateThreadScope(const UpdateThreadScope&) = delete;
    UpdateThreadScope& operator=(const UpdateThreadScope&) = delete;

  private:
    bool previous_;
};

void EnsureUpdateThread();

} // namespace panlid2
