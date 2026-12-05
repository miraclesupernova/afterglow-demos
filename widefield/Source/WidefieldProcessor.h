/// @file WidefieldProcessor.h
/// Widefield: mid/side width, with the side's low end removed below a crossover so the bass
/// stays mono, and an output trim (WidefieldDsp). The licence is LicensedProcessor's.
#pragma once

#include "WidefieldDsp.h"

#include <LicensedProcessor.h>

class WidefieldProcessor final : public demos::LicensedProcessor {
  public:
    WidefieldProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 0.0; }

  private:
    void prepareEffect(double sampleRate, int samplesPerBlock, int channels) override;
    void processEffect(juce::AudioBuffer<float>& buffer) override;
    demos::WidefieldSettings settings() const noexcept;

    std::atomic<float>* width_;
    std::atomic<float>* monoBelow_;
    std::atomic<float>* output_;
    demos::WidefieldDsp dsp_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WidefieldProcessor)
};
