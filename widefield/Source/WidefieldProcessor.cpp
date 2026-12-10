// Widefield's parameters, audio and editor.
#include "WidefieldProcessor.h"

#include <DemoEditor.h>

namespace {

juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    using juce::AudioParameterFloat;
    using juce::NormalisableRange;
    using juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"width", 1}, "Width", NormalisableRange<float>(0.0F, 200.0F, 1.0F), 140.0F,
        juce::AudioParameterFloatAttributes().withLabel("%")));
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"monoBelow", 1}, "Mono below",
        NormalisableRange<float>(20.0F, 500.0F, 1.0F, 0.5F), 120.0F,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"output", 1}, "Output", NormalisableRange<float>(-24.0F, 12.0F, 0.1F), 0.0F,
        juce::AudioParameterFloatAttributes().withLabel("dB")));
    return l;
}

} // namespace

WidefieldProcessor::WidefieldProcessor()
    : LicensedProcessor(layout()), width_(parameters().getRawParameterValue("width")),
      monoBelow_(parameters().getRawParameterValue("monoBelow")),
      output_(parameters().getRawParameterValue("output")) {}

demos::WidefieldSettings WidefieldProcessor::settings() const noexcept {
    return {width_->load() / 100.0F, monoBelow_->load(), output_->load()};
}

void WidefieldProcessor::prepareEffect(double sampleRate, int samplesPerBlock, int) {
    dsp_.prepare(sampleRate, samplesPerBlock, settings());
}

void WidefieldProcessor::processEffect(juce::AudioBuffer<float>& buffer) {
    dsp_.process(buffer, settings());
}

namespace {

/// Afterglow's palette turned to day: deep indigo on its warm paper, for a light theme.
afterglow::juce_adapter::Branding widefieldLook() {
    afterglow::juce_adapter::Branding b;
    b.appearance = afterglow::juce_adapter::Branding::Appearance::light;
    b.background = juce::Colour(0xFFF7F2EC);
    b.accent = juce::Colour(0xFF3B2F7A);
    return b;
}

} // namespace

juce::AudioProcessorEditor* WidefieldProcessor::createEditor() {
    return new demos::DemoEditor(
        *this, {demos::Model::Floating,
                "A stereo widener that keeps the low end mono and centred.",
                {{"width", "Width"}, {"monoBelow", "Mono below"}, {"output", "Output"}},
                widefieldLook()});
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new WidefieldProcessor();
}
