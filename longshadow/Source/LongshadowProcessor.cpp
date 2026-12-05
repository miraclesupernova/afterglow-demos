// Longshadow's parameters, audio and editor.
#include "LongshadowProcessor.h"

#include <DemoEditor.h>

namespace {

juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    using juce::AudioParameterFloat;
    using juce::NormalisableRange;
    using juce::ParameterID;
    const auto pct = juce::AudioParameterFloatAttributes().withLabel("%");
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"time", 1}, "Time",
        NormalisableRange<float>(20.0F, demos::LongshadowDsp::kMaxMs, 1.0F, 0.4F), 380.0F,
        juce::AudioParameterFloatAttributes().withLabel("ms")));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"feedback", 1}, "Feedback",
                                                NormalisableRange<float>(0.0F, 90.0F, 1.0F), 40.0F,
                                                pct));
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"damping", 1}, "Damping",
        NormalisableRange<float>(800.0F, 16000.0F, 1.0F, 0.3F), 5000.0F,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"spread", 1}, "Spread",
                                                NormalisableRange<float>(0.0F, 100.0F, 1.0F), 30.0F,
                                                pct));
    l.add(std::make_unique<AudioParameterFloat>(
        ParameterID{"mix", 1}, "Mix", NormalisableRange<float>(0.0F, 100.0F, 1.0F), 30.0F, pct));
    return l;
}

} // namespace

LongshadowProcessor::LongshadowProcessor()
    : LicensedProcessor(layout()), time_(parameters().getRawParameterValue("time")),
      feedback_(parameters().getRawParameterValue("feedback")),
      damping_(parameters().getRawParameterValue("damping")),
      spread_(parameters().getRawParameterValue("spread")),
      mix_(parameters().getRawParameterValue("mix")) {}

demos::LongshadowSettings LongshadowProcessor::settings() const noexcept {
    return {time_->load(), feedback_->load() / 100.0F, damping_->load(), spread_->load() / 100.0F,
            mix_->load() / 100.0F};
}

void LongshadowProcessor::prepareEffect(double sampleRate, int samplesPerBlock, int channels) {
    dsp_.prepare(sampleRate, samplesPerBlock, channels, settings());
}

void LongshadowProcessor::processEffect(juce::AudioBuffer<float>& buffer) {
    dsp_.process(buffer, settings());
}

juce::AudioProcessorEditor* LongshadowProcessor::createEditor() {
    return new demos::DemoEditor(*this, {demos::Model::Subscription,
                                         "A delay in milliseconds: no tempo, just time.",
                                         {{"time", "Time"},
                                          {"feedback", "Feedback"},
                                          {"damping", "Damping"},
                                          {"spread", "Spread"},
                                          {"mix", "Mix"}}});
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new LongshadowProcessor();
}
