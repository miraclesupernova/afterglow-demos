/// @file EmberlineDsp.h
/// Emberline's audio, apart from the plugin so the tests can run it: drive into a soft curve at
/// twice the sample rate, a DC blocker, a tone control, a dry/wet mix and an output trim. Every
/// parameter ramps (Smoothing.h); the dry signal waits for the oversampler, so the mix never
/// comb-filters. Real-time safe once prepared.
#pragma once

#include <OnePole.h>
#include <juce_dsp/juce_dsp.h>

namespace demos {

/// Emberline's parameters, in the units the plugin shows.
struct EmberlineSettings {
    float driveDb = 6.0F;
    float warmth = 0.3F; ///< 0 to 1.
    float toneHz = 12000.0F;
    float mix = 1.0F; ///< 0 (dry) to 1 (wet).
    float outputDb = 0.0F;
};

class EmberlineDsp {
  public:
    /// Allocates for blocks of up to maxBlock samples; the ramps start at initial.
    void prepare(double sampleRate, int maxBlock, int channels, const EmberlineSettings& initial);
    /// The delay the oversampler adds, in whole samples: report it to the host.
    int latency() const noexcept { return latency_; }
    /// Processes up to two channels in place, ramping towards settings. A block longer than
    /// prepare() allowed passes through untouched.
    void process(juce::AudioBuffer<float>& buffer, const EmberlineSettings& settings) noexcept;

  private:
    void setTargets(const EmberlineSettings& s) noexcept;
    void delayDry(const juce::AudioBuffer<float>& buffer, int channels, int samples) noexcept;
    void shape(juce::dsp::AudioBlock<float>& up) noexcept;

    using Multiplicative = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative>;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling_;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay_;
    juce::AudioBuffer<float> dry_;
    int latency_ = 0;
    double sampleRate_ = 44100.0;
    float dcPole_ = 0.0F;
    // Drive and warmth run at twice the rate; their ramps are filled once a block and shared
    // by the channels.
    Multiplicative drive_, gain_;
    juce::SmoothedValue<float> warmth_, toneCoefficient_, mix_;
    std::vector<float> driveRamp_, warmthRamp_, toneRamp_, mixRamp_, gainRamp_;
    std::array<OnePole, 2> tone_;
    std::array<DcBlocker, 2> dcBlockers_;
};

} // namespace demos
