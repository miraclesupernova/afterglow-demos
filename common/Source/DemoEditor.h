/// @file DemoEditor.h
/// Every demo's editor: the licence strip on top, then either the demo's knobs or the SDK's
/// ActivationComponent. The licence screen opens on its own once, when the licence turns out
/// not to let the plugin play, closes on its own when the licence starts letting it play
/// (LicenceScreen.h), and opens from the strip's Licence button at any time.
#pragma once

#include "DemoLook.h"
#include "LicenceBar.h"
#include "LicenceScreen.h"
#include "LicensedProcessor.h"

#include <vector>

namespace demos {

/// One knob: a parameter ID from the processor's layout, and its label.
struct Knob {
    juce::String parameterId;
    juce::String label;
};

/// What a demo's editor shows.
struct EditorSpec {
    Model model = Model::Perpetual;
    juce::String tagline;    ///< What the effect does, while the licence has nothing to say.
    std::vector<Knob> knobs; ///< Left to right.
    /// The demo's look: its accent and background, from which the SDK derives the whole theme
    /// of the licence screens; the knobs and the licence strip follow it.
    afterglow::juce_adapter::Branding branding;
    /// Opens the plugin's feedback form, from a button in the strip; none, no button.
    std::function<void()> onFeedback = {};
};

/// The editor; the processor must outlive it, as JUCE guarantees.
class DemoEditor final : public juce::AudioProcessorEditor, private juce::ChangeListener {
  public:
    DemoEditor(LicensedProcessor& owner, EditorSpec spec);
    ~DemoEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    /// Shows the licence screen in place of the knobs, or the knobs again: what the strip's
    /// Licence and Back buttons do.
    void showLicence(bool show);

  private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;

    struct Control {
        juce::Slider slider{juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow};
        juce::Label label;
        std::unique_ptr<juce::SliderParameterAttachment> attachment;
    };

    DemoLook look_; // first: the children below use it until they are gone
    afterglow::juce_adapter::LicenseController& license_;
    LicenceBar bar_;
    std::vector<std::unique_ptr<Control>> controls_;
    afterglow::juce_adapter::ActivationComponent activation_;
    juce::Rectangle<int> knobsCard_; ///< Where the knobs sit, drawn as a card behind them.
    bool licenceShowing_ = false;
    LicenceScreenRule screenRule_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DemoEditor)
};

} // namespace demos
