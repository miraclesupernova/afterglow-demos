/// @file EmberlineProcessor.h
/// Emberline: drive into a soft curve at twice the sample rate, a tone control, a dry/wet mix
/// and an output trim (EmberlineDsp). The licence is LicensedProcessor's; the strip's Feedback
/// button opens the SDK's feedback form.
#pragma once

#include "EmberlineDsp.h"

#include <LicensedProcessor.h>

class EmberlineProcessor final : public demos::LicensedProcessor {
  public:
    EmberlineProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 0.0; }

  private:
    void prepareEffect(double sampleRate, int samplesPerBlock, int channels) override;
    void processEffect(juce::AudioBuffer<float>& buffer) override;
    demos::EmberlineSettings settings() const noexcept;

    std::atomic<float>* drive_;
    std::atomic<float>* warmth_;
    std::atomic<float>* tone_;
    std::atomic<float>* mix_;
    std::atomic<float>* output_;
    demos::EmberlineDsp dsp_;
    // Here, not in the editor: what was typed, and a message on its way, outlive the window.
    afterglow::juce_adapter::PluginFeedback feedback_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EmberlineProcessor)
};
