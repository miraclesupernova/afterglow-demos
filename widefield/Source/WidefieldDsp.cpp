// Widefield's audio (WidefieldDsp.h).
#include "WidefieldDsp.h"

#include "MidSide.h"

#include <Smoothing.h>

namespace demos {

void WidefieldDsp::prepare(double sampleRate, int maxBlock, const WidefieldSettings& initial) {
    sideHighPass_.setType(juce::dsp::LinkwitzRileyFilterType::highpass);
    sideHighPass_.prepare({sampleRate, static_cast<juce::uint32>(maxBlock), 1});
    sideHighPass_.setCutoffFrequency(initial.monoBelowHz);
    sideHighPass_.reset();
    width_.reset(sampleRate, kSmoothingSeconds);
    width_.setCurrentAndTargetValue(initial.width);
    monoBelow_.reset(sampleRate, kSmoothingSeconds);
    monoBelow_.setCurrentAndTargetValue(initial.monoBelowHz);
    gain_.reset(sampleRate, kSmoothingSeconds);
    gain_.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(initial.outputDb));
}

void WidefieldDsp::process(juce::AudioBuffer<float>& buffer,
                           const WidefieldSettings& settings) noexcept {
    width_.setTargetValue(settings.width);
    monoBelow_.setTargetValue(settings.monoBelowHz);
    gain_.setTargetValue(juce::Decibels::decibelsToGain(settings.outputDb));
    const int samples = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) {
        auto* data = buffer.getWritePointer(0);
        for (int i = 0; i < samples; ++i) {
            data[i] *= gain_.getNextValue();
        }
        return;
    }
    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    for (int i = 0; i < samples; ++i) {
        // The crossover's filter takes a new cutoff each sample while it moves.
        if (monoBelow_.isSmoothing()) {
            sideHighPass_.setCutoffFrequency(monoBelow_.getNextValue());
        }
        const auto ms = toMidSide({left[i], right[i]});
        const float side = sideHighPass_.processSample(0, ms.side);
        const auto out = fromMidSide(ms.mid, side, width_.getNextValue());
        const float gain = gain_.getNextValue();
        left[i] = gain * out.left;
        right[i] = gain * out.right;
    }
}

} // namespace demos
