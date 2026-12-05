/// @file LicenceHints.h
/// What each demo says beside the SDK's headline: the licence model in the customer's words,
/// and what to do next (start the trial, borrow the seat, renew the subscription). This is the
/// plugin's part, not the SDK's: the SDK reports the state, the plugin explains its own offer.
#pragma once

#include <afterglow_juce/afterglow_juce.h>

namespace demos {

/// How the demo is sold.
enum class Model {
    Perpetual,    ///< Node-locked, yours for good, with a trial (Emberline).
    Floating,     ///< Shared seats, with borrowing (Widefield).
    Subscription, ///< Monthly, with rent-to-own (Longshadow).
};

/// What the buttons beside the hint should offer. Asking the server again after a renewal is
/// the SDK's: its licence screen offers Check now on an expired licence, and a launch asks at
/// once.
struct Offer {
    juce::String hint;  ///< One line under the headline.
    bool buy = false;   ///< Show the buy link.
    bool renew = false; ///< Show the customer portal, to renew.
};

/// The hint and offers for this view, dated by View::nowUnix. pluginName is the plugin's name;
/// version is the build's.
Offer offerFor(Model model, const afterglow::juce_adapter::View& view,
               const juce::String& pluginName, const juce::String& version,
               std::int64_t releaseDateUnix);

} // namespace demos
