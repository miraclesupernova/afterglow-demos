/// @file WidefieldDsp.h
/// Widefield's audio, apart from the plugin so the tests can run it: mid/side width, with the
/// side's low end removed below a crossover so the bass stays mono, and an output trim. Every
/// parameter ramps (Smoothing.h). Real-time safe once prepared.
#pragma once

#include <juce_dsp/juce_dsp.h>

namespace demos {

/// Widefield's parameters, in the units the plugin shows.
struct WidefieldSettings {
    float width = 1.4F; ///< 0 (mono) to 2 (twice as wide).
    float monoBelowHz = 120.0F;
    float outputDb = 0.0F;
};

class WidefieldDsp {
  public:
    /// The ramps start at initial.
    void prepare(double sampleRate, int maxBlock, const WidefieldSettings& initial);
    /// Processes in place, ramping towards settings. Mono has no width: only the trim applies.
    void process(juce::AudioBuffer<float>& buffer, const WidefieldSettings& settings) noexcept;

  private:
    juce::dsp::LinkwitzRileyFilter<float> sideHighPass_;
    juce::SmoothedValue<float> width_;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> monoBelow_, gain_;
};

} // namespace demos
