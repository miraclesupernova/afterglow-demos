/// @file LicenceScreen.h
/// When the editor's licence screen opens and closes by itself. It opens once, when the licence
/// turns out not to let the plugin play: that is what the customer needs next. It closes when
/// the licence starts letting the plugin play (a trial started, a serial activated, a seat
/// taken), so the customer who chose Start trial is back at the knobs, not left on a screen
/// whose only way out reads as cancelling.
#pragma once

#include <afterglow/license_state.hpp>
#include <optional>

namespace demos {

/// One editor's rule; it remembers what it has already done.
class LicenceScreenRule {
  public:
    enum class Step { Stay, Open, Close };

    /// What the screen does now that the licence is snapshot, while it is showing or not.
    Step next(const afterglow::Snapshot& snapshot, bool showing);

  private:
    bool opened_ = false;         ///< Opened itself once already: only once, so Back works.
    std::optional<bool> allowed_; ///< Whether the last known licence let the plugin play.
};

} // namespace demos
