#include "panlid2/audio/Sample.hh"
#include "panlid2/audio/IAudioStore.hh"

namespace panlid2 {

void Sample::Play(float volume) const {
    if (key_.Key == 0 || store_ == nullptr) {
        return;
    }

    store_->PlaySample(key_, volume);
}

} // namespace panlid2
