// When the licence screen opens and closes by itself (LicenceScreen.h).
#include "LicenceScreen.h"

namespace demos {

LicenceScreenRule::Step LicenceScreenRule::next(const afterglow::Snapshot& snapshot, bool showing) {
    if (snapshot.state == afterglow::LicenseState::Loading) {
        return Step::Stay;
    }
    const bool allowed = afterglow::allowsNewSession(snapshot);
    const bool wasRefused = allowed_.has_value() && !*allowed_;
    allowed_ = allowed;
    if (!allowed && !opened_) {
        opened_ = true;
        return showing ? Step::Stay : Step::Open;
    }
    // Only a change to playing closes it: a customer who opened the screen while licensed (to
    // check now, or to remove the licence) stays on it.
    if (allowed && wasRefused && showing) {
        return Step::Close;
    }
    return Step::Stay;
}

} // namespace demos
