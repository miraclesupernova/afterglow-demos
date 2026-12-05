/// @file LicensedProcessor.h
/// The licensing every demo shares, as a merchant's plugin would have it: a PluginSession
/// started from prepareToPlay, the plugin's own processing, then the LicenseGate on every
/// block. A demo subclasses it with its parameters and its effect.
#pragma once

#include <afterglow_juce/afterglow_juce.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace demos {

/// A stereo (or mono) effect gated by the licence.
class LicensedProcessor : public juce::AudioProcessor {
  public:
    explicit LicensedProcessor(juce::AudioProcessorValueTreeState::ParameterLayout layout);

    void prepareToPlay(double sampleRate, int samplesPerBlock) final;
    void releaseResources() final {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const final;
    using juce::AudioProcessor::processBlock; // the double-precision overload stays JUCE's
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) final;

    bool hasEditor() const final { return true; }
    const juce::String getName() const final { return JucePlugin_Name; }
    bool acceptsMidi() const final { return false; }
    bool producesMidi() const final { return false; }
    int getNumPrograms() final { return 1; }
    int getCurrentProgram() final { return 0; }
    void setCurrentProgram(int) final {}
    const juce::String getProgramName(int) final { return {}; }
    void changeProgramName(int, const juce::String&) final {}
    void getStateInformation(juce::MemoryBlock& dest) final;
    void setStateInformation(const void* data, int size) final;

    /// The licence, for the editor (message thread).
    afterglow::juce_adapter::LicenseController& license() { return session_.controller(); }
    juce::AudioProcessorValueTreeState& parameters() { return parameters_; }

  protected:
    /// Called from prepareToPlay, after the licence session starts.
    virtual void prepareEffect(double sampleRate, int samplesPerBlock, int channels) = 0;
    /// The effect, in place. The gate runs after it.
    virtual void processEffect(juce::AudioBuffer<float>& buffer) = 0;

  private:
    afterglow::juce_adapter::PluginSession session_;
    afterglow::juce_adapter::LicenseGate gate_;
    juce::AudioProcessorValueTreeState parameters_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LicensedProcessor)
};

} // namespace demos
