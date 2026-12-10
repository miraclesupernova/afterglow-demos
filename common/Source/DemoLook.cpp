// Knobs in the skin's theme: a sunken dial, the value as an arc in the primary colour.
#include "DemoLook.h"

namespace demos {

DemoLook::DemoLook(const afterglow::juce_adapter::Branding& branding) : SkinLookAndFeel(branding) {
    const auto& p = palette();
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(p.text));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, juce::Colour(p.text));
}

void DemoLook::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                float position, float startAngle, float endAngle,
                                juce::Slider& slider) {
    const auto& p = palette();
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(6.0F);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0F;
    const auto centre = bounds.getCentre();
    const auto angle = startAngle + position * (endAngle - startAngle);
    const auto stroke =
        juce::PathStrokeType(4.0F, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius, radius, 0.0F, startAngle, endAngle, true);
    g.setColour(juce::Colour(p.line));
    g.strokePath(track, stroke);

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, radius, radius, 0.0F, startAngle, angle, true);
    g.setColour(slider.isEnabled() ? juce::Colour(p.primary) : juce::Colour(p.subtle));
    g.strokePath(value, stroke);

    // Sunken, with a hairline: on a light theme the raised colour is the card's own white.
    const auto dial = radius - 9.0F;
    const auto face = juce::Rectangle<float>(dial * 2.0F, dial * 2.0F).withCentre(centre);
    g.setColour(theme().sunken);
    g.fillEllipse(face);
    g.setColour(theme().divider);
    g.drawEllipse(face.reduced(0.5F), 1.0F);
    const auto tip = centre.getPointOnCircumference(dial - 4.0F, angle);
    g.setColour(juce::Colour(p.text));
    g.drawLine({centre.getPointOnCircumference(dial * 0.35F, angle), tip}, 2.5F);
}

juce::Label* DemoLook::createSliderTextBox(juce::Slider& slider) {
    auto* box = SkinLookAndFeel::createSliderTextBox(slider);
    box->setFont(uiFont(13.0F, 500));
    return box;
}

} // namespace demos
