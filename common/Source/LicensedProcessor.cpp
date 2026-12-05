// The licence around every demo's audio.
#include "LicensedProcessor.h"

namespace demos {

LicensedProcessor::LicensedProcessor(juce::AudioProcessorValueTreeState::ParameterLayout layout)
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters_(*this, nullptr, "state", std::move(layout)) {}

void LicensedProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    // Starts the licence controller once per binary. Never from the constructor: hosts
    // construct plugins while scanning, and the SDK makes no call until this.
    session_.prepare();
    gate_.prepare(sampleRate);
    prepareEffect(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

bool LicensedProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) &&
           out == layouts.getMainInputChannelSet();
}

void LicensedProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    processEffect(buffer);
    // Last, so its fade is the last thing applied. audioEnabled() is lock-free: it reads what
    // the controller published, and never mutes a session that is playing.
    gate_.process(buffer,
                  session_.audioEnabled(
                      afterglow::juce_adapter::PluginSession::transportPlaying(getPlayHead())));
}

void LicensedProcessor::getStateInformation(juce::MemoryBlock& dest) {
    if (const auto xml = parameters_.copyState().createXml()) {
        copyXmlToBinary(*xml, dest);
    }
}

void LicensedProcessor::setStateInformation(const void* data, int size) {
    if (const auto xml = getXmlFromBinary(data, size);
        xml != nullptr && xml->hasTagName(parameters_.state.getType())) {
        parameters_.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

} // namespace demos
