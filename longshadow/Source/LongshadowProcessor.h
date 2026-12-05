/// @file LongshadowProcessor.h
/// Longshadow: a delay in milliseconds with feedback, damping in the feedback path, a stereo
/// spread and a dry/wet mix (LongshadowDsp). The licence is LicensedProcessor's.
#pragma once

#include "LongshadowDsp.h"

#include <LicensedProcessor.h>

class LongshadowProcessor final : public demos::LicensedProcessor {
  public:
    LongshadowProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 10.0; }

  private:
    void prepareEffect(double sampleRate, int samplesPerBlock, int channels) override;
    void processEffect(juce::AudioBuffer<float>& buffer) override;
    demos::LongshadowSettings settings() const noexcept;

    std::atomic<float>* time_;
    std::atomic<float>* feedback_;
    std::atomic<float>* damping_;
    std::atomic<float>* spread_;
    std::atomic<float>* mix_;
    demos::LongshadowDsp dsp_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LongshadowProcessor)
};
