/// @file LicenceBar.h
/// The strip across the top of every demo: its name, the SDK's headline for the licence, the
/// demo's hint (LicenceHints.h), and the buttons that fit: the licence screen, feedback, the
/// buy link, the customer portal. It listens to the LicenseController, on the message thread.
#pragma once

#include "LicenceHints.h"

namespace demos {

/// A ChangeListener on the controller that keeps the headline current.
class LicenceBar final : public juce::Component, private juce::ChangeListener, private juce::Timer {
  public:
    /// The strip's height: the name, the headline and two lines of hint.
    static constexpr int kHeight = 108;

    LicenceBar(afterglow::juce_adapter::LicenseController& license, Model model,
               juce::String tagline);
    ~LicenceBar() override;

    /// Called when the customer asks for the licence screen, or to go back.
    std::function<void()> onLicenceClicked;
    /// Shows a Feedback button that calls this. Before it, there is none.
    void setOnFeedback(std::function<void()> onFeedback);
    /// Whether the licence screen is showing: the button's label follows it, and Buy and the TEST
    /// badge hide (the screen has its own).
    void setLicenceShowing(bool showing);

    void paint(juce::Graphics& g) override;
    void resized() override;
    /// Takes the type and the words' colours from the look (the demo's SkinLookAndFeel).
    void lookAndFeelChanged() override;

  private:
    static constexpr int kHintHeight = 36; ///< Two lines of the hint's 13-pixel type.

    void changeListenerCallback(juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override { refresh(); } // "Trial: 9 days left" moves on its own
    void refresh();

    afterglow::juce_adapter::LicenseController& license_;
    Model model_;
    juce::String tagline_;
    juce::Label headline_, hint_;
    juce::TextButton licence_{"Licence"}, feedback_{"Feedback"}, buy_{"Buy"}, renew_{"Renew"};
    bool licenceShowing_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LicenceBar)
};

} // namespace demos
