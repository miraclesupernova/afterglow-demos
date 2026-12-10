/// @file DemoLook.h
/// The demos' shared look: the SDK's skin (SkinLookAndFeel) in the demo's own branding, the
/// same theme its licence screens are drawn in, with rotary knobs drawn to match.
#pragma once

#include <afterglow_juce/afterglow_juce.h>

namespace demos {

/// SkinLookAndFeel plus knobs.
class DemoLook final : public afterglow::juce_adapter::SkinLookAndFeel {
  public:
    explicit DemoLook(const afterglow::juce_adapter::Branding& branding);

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position,
                          float startAngle, float endAngle, juce::Slider& slider) override;
    /// The knob's value, in the licence screen's typeface.
    juce::Label* createSliderTextBox(juce::Slider& slider) override;

    juce::Colour colour(std::uint32_t argb) const { return juce::Colour(argb); }
};

} // namespace demos
