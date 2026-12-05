/// @file LongshadowDsp.h
/// Longshadow's audio, apart from the plugin so the tests can run it: a delay in milliseconds
/// with feedback, damping in the feedback path, a stereo spread and a dry/wet mix. Every
/// parameter ramps (Smoothing.h). Real-time safe once prepared.
#pragma once

#include <OnePole.h>
#include <juce_dsp/juce_dsp.h>

namespace demos {

/// Longshadow's parameters, in the units the plugin shows.
struct LongshadowSettings {
    float timeMs = 380.0F;
    float feedback = 0.4F; ///< 0 to 0.9.
    float dampingHz = 5000.0F;
    float spread = 0.3F; ///< 0 to 1.
    float mix = 0.3F;    ///< 0 (dry) to 1 (wet).
};

class LongshadowDsp {
  public:
    /// The longest delay, and so the delay line's length.
    static constexpr float kMaxMs = 2000.0F;

    /// Allocates the delay line; the ramps start at initial.
    void prepare(double sampleRate, int maxBlock, int channels, const LongshadowSettings& initial);
    /// Processes up to two channels in place, ramping towards settings.
    void process(juce::AudioBuffer<float>& buffer, const LongshadowSettings& settings) noexcept;

  private:
    void setTargets(const LongshadowSettings& s) noexcept;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> line_;
    // A time change glides, like tape, instead of clicking; so does every other parameter.
    std::array<juce::SmoothedValue<float>, 2> times_;
    juce::SmoothedValue<float> feedback_, damping_, mix_;
    std::array<OnePole, 2> dampers_;
    double sampleRate_ = 44100.0;
    float maxSamples_ = 1.0F;
};

} // namespace demos
