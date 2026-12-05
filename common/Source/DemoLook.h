/// @file DemoLook.h
/// The demos' shared look: the SDK's skin (SkinLookAndFeel, the same palette as the activation
/// screens), with rotary knobs drawn to match.
#pragma once

#include <afterglow_juce/afterglow_juce.h>

namespace demos {

/// SkinLookAndFeel plus knobs.
class DemoLook final : public afterglow::juce_adapter::SkinLookAndFeel {
  public:
    DemoLook();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float position,
                          float startAngle, float endAngle, juce::Slider& slider) override;

    juce::Colour colour(std::uint32_t argb) const { return juce::Colour(argb); }
};

} // namespace demos
