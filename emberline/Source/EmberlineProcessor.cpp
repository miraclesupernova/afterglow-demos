// Emberline's parameters, audio and editor.
#include "EmberlineProcessor.h"

#include <DemoEditor.h>

namespace {

juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    using juce::AudioParameterFloat;
    using juce::NormalisableRange;
    using juce::ParameterID;
    const auto db = juce::AudioParameterFloatAttributes().withLabel("dB");
    const auto pct = juce::AudioParameterFloatAttributes().withLabel("%");
    const auto hz = juce::AudioParameterFloatAttributes().withLabel("Hz");
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"drive", 1}, "Drive", NormalisableRange<float>(0.0F, 24.0F, 0.1F), 6.0F, db));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"warmth", 1}, "Warmth",
                                                NormalisableRange<float>(0.0F, 100.0F, 1.0F), 30.0F,
                                                pct));
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"tone", 1}, "Tone", NormalisableRange<float>(1000.0F, 20000.0F, 1.0F, 0.3F),
        12000.0F, hz));
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"mix", 1}, "Mix", NormalisableRange<float>(0.0F, 100.0F, 1.0F), 100.0F, pct));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"output", 1}, "Output",
                                                NormalisableRange<float>(-24.0F, 12.0F, 0.1F), 0.0F,
                                                db));
    return l;
}

} // namespace

EmberlineProcessor::EmberlineProcessor()
    : LicensedProcessor(layout()), drive_(parameters().getRawParameterValue("drive")),
      warmth_(parameters().getRawParameterValue("warmth")),
      tone_(parameters().getRawParameterValue("tone")),
      mix_(parameters().getRawParameterValue("mix")),
      output_(parameters().getRawParameterValue("output")) {}

demos::EmberlineSettings EmberlineProcessor::settings() const noexcept {
    return {drive_->load(), warmth_->load() / 100.0F, tone_->load(), mix_->load() / 100.0F,
            output_->load()};
}

void EmberlineProcessor::prepareEffect(double sampleRate, int samplesPerBlock, int channels) {
    dsp_.prepare(sampleRate, samplesPerBlock, channels, settings());
    // The oversampler delays the sound: the host lines the track up with the others.
    setLatencySamples(dsp_.latency());
}

void EmberlineProcessor::processEffect(juce::AudioBuffer<float>& buffer) {
    dsp_.process(buffer, settings());
}

namespace {

/// Afterglow's own look: amber on deep indigo, as its console and checkout are.
afterglow::juce_adapter::Branding emberlineLook() {
    afterglow::juce_adapter::Branding b;
    b.appearance = afterglow::juce_adapter::Branding::Appearance::Dark;
    b.background = juce::Colour(0xFF15122B);
    b.accent = juce::Colour(0xFFFFC062);
    return b;
}

} // namespace

juce::AudioProcessorEditor* EmberlineProcessor::createEditor() {
    feedback_.setBranding(emberlineLook());
    return new demos::DemoEditor(*this, {demos::Model::Perpetual,
                                         "A soft saturator: warmth and grit, never harsh.",
                                         {{"drive", "Drive"},
                                          {"warmth", "Warmth"},
                                          {"tone", "Tone"},
                                          {"mix", "Mix"},
                                          {"output", "Output"}},
                                         emberlineLook(),
                                         [this] { feedback_.open(); }});
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new EmberlineProcessor();
}
