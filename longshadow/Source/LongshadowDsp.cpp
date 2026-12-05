// Longshadow's audio (LongshadowDsp.h).
#include "LongshadowDsp.h"

#include "DelayMath.h"

#include <Smoothing.h>

namespace demos {

void LongshadowDsp::prepare(double sampleRate, int maxBlock, int channels,
                            const LongshadowSettings& initial) {
    sampleRate_ = sampleRate;
    // Room for the longest time with the widest spread.
    maxSamples_ = static_cast<float>(std::ceil(kMaxMs * 1.5 * 0.001 * sampleRate));
    line_.setMaximumDelayInSamples(static_cast<int>(maxSamples_) + 2);
    line_.prepare({sampleRate, static_cast<juce::uint32>(maxBlock),
                   static_cast<juce::uint32>(juce::jlimit(1, 2, channels))});
    line_.reset();
    for (auto& t : times_) {
        t.reset(sampleRate, 0.08); // longer than the others: a time change bends the pitch
    }
    for (auto* s : {&feedback_, &damping_, &mix_}) {
        s->reset(sampleRate, kSmoothingSeconds);
    }
    setTargets(initial);
    for (auto* s : {&times_[0], &times_[1], &feedback_, &damping_, &mix_}) {
        s->setCurrentAndTargetValue(s->getTargetValue());
    }
    for (auto& d : dampers_) {
        d.reset();
    }
}

void LongshadowDsp::setTargets(const LongshadowSettings& s) noexcept {
    times_[0].setTargetValue(s.timeMs);
    times_[1].setTargetValue(spreadMs(s.timeMs, s.spread));
    feedback_.setTargetValue(s.feedback);
    damping_.setTargetValue(onePoleCoefficient(s.dampingHz, sampleRate_));
    mix_.setTargetValue(s.mix);
}

void LongshadowDsp::process(juce::AudioBuffer<float>& buffer,
                            const LongshadowSettings& settings) noexcept {
    const int channels = juce::jmin(buffer.getNumChannels(), 2);
    setTargets(settings);
    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        const float feedback = feedback_.getNextValue();
        const float coefficient = damping_.getNextValue();
        const float wet = mix_.getNextValue();
        for (int ch = 0; ch < channels; ++ch) {
            const auto c = static_cast<std::size_t>(ch);
            auto* data = buffer.getWritePointer(ch);
            const float delayed = line_.popSample(
                ch, delaySamples(times_[c].getNextValue(), sampleRate_, maxSamples_));
            const float damped = dampers_[c].process(delayed, coefficient);
            line_.pushSample(ch, data[i] + feedback * damped);
            data[i] = (1.0F - wet) * data[i] + wet * damped;
        }
    }
}

} // namespace demos
