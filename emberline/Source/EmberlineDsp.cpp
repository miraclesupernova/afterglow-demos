// Emberline's audio (EmberlineDsp.h).
#include "EmberlineDsp.h"

#include "EmberlineCurve.h"

#include <Smoothing.h>

namespace demos {

void EmberlineDsp::prepare(double sampleRate, int maxBlock, int channels,
                           const EmberlineSettings& initial) {
    sampleRate_ = sampleRate;
    const int used = juce::jlimit(1, 2, channels);
    // Twice the rate, so the harmonics the curve adds fold back less. Linear-phase filters with
    // a whole-sample delay: the dry signal is delayed by the same amount, and the two line up.
    oversampling_ = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<std::size_t>(used), 1,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling_->initProcessing(static_cast<std::size_t>(maxBlock));
    latency_ = juce::roundToInt(oversampling_->getLatencyInSamples());
    dryDelay_.setMaximumDelayInSamples(latency_ + 1);
    dryDelay_.prepare(
        {sampleRate, static_cast<juce::uint32>(maxBlock), static_cast<juce::uint32>(used)});
    dryDelay_.setDelay(static_cast<float>(latency_));
    dryDelay_.reset();
    dry_.setSize(used, maxBlock);
    dcPole_ = dcBlockerCoefficient(5.0F, sampleRate);

    for (auto* ramp : {&driveRamp_, &warmthRamp_}) {
        ramp->assign(static_cast<std::size_t>(maxBlock) * 2, 0.0F);
    }
    for (auto* ramp : {&toneRamp_, &mixRamp_, &gainRamp_}) {
        ramp->assign(static_cast<std::size_t>(maxBlock), 0.0F);
    }
    drive_.reset(sampleRate * 2.0, kSmoothingSeconds);
    warmth_.reset(sampleRate * 2.0, kSmoothingSeconds);
    for (auto* s : {&toneCoefficient_, &mix_}) {
        s->reset(sampleRate, kSmoothingSeconds);
    }
    gain_.reset(sampleRate, kSmoothingSeconds);
    setTargets(initial);
    drive_.setCurrentAndTargetValue(drive_.getTargetValue());
    warmth_.setCurrentAndTargetValue(warmth_.getTargetValue());
    toneCoefficient_.setCurrentAndTargetValue(toneCoefficient_.getTargetValue());
    mix_.setCurrentAndTargetValue(mix_.getTargetValue());
    gain_.setCurrentAndTargetValue(gain_.getTargetValue());
    for (auto& f : tone_) {
        f.reset();
    }
    for (auto& b : dcBlockers_) {
        b.reset();
    }
}

void EmberlineDsp::setTargets(const EmberlineSettings& s) noexcept {
    drive_.setTargetValue(juce::Decibels::decibelsToGain(s.driveDb));
    warmth_.setTargetValue(s.warmth);
    toneCoefficient_.setTargetValue(onePoleCoefficient(s.toneHz, sampleRate_));
    mix_.setTargetValue(s.mix);
    gain_.setTargetValue(juce::Decibels::decibelsToGain(s.outputDb));
}

void EmberlineDsp::delayDry(const juce::AudioBuffer<float>& buffer, int channels,
                            int samples) noexcept {
    for (int ch = 0; ch < channels; ++ch) {
        const auto* in = buffer.getReadPointer(ch);
        auto* out = dry_.getWritePointer(ch);
        for (int i = 0; i < samples; ++i) {
            dryDelay_.pushSample(ch, in[i]);
            out[i] = dryDelay_.popSample(ch);
        }
    }
}

void EmberlineDsp::shape(juce::dsp::AudioBlock<float>& up) noexcept {
    const auto n = up.getNumSamples();
    for (std::size_t i = 0; i < n; ++i) {
        driveRamp_[i] = drive_.getNextValue();
        warmthRamp_[i] = warmth_.getNextValue();
    }
    for (std::size_t ch = 0; ch < up.getNumChannels(); ++ch) {
        auto* data = up.getChannelPointer(ch);
        for (std::size_t i = 0; i < n; ++i) {
            data[i] = emberline(data[i], driveRamp_[i], warmthRamp_[i]);
        }
    }
}

void EmberlineDsp::process(juce::AudioBuffer<float>& buffer,
                           const EmberlineSettings& settings) noexcept {
    const int channels = juce::jmin(buffer.getNumChannels(), dry_.getNumChannels());
    const int samples = buffer.getNumSamples();
    if (oversampling_ == nullptr || samples > dry_.getNumSamples()) {
        return;
    }
    setTargets(settings);
    delayDry(buffer, channels, samples);
    juce::dsp::AudioBlock<float> block(buffer.getArrayOfWritePointers(),
                                       static_cast<std::size_t>(channels),
                                       static_cast<std::size_t>(samples));
    auto up = oversampling_->processSamplesUp(block);
    shape(up);
    oversampling_->processSamplesDown(block);

    for (std::size_t i = 0; i < static_cast<std::size_t>(samples); ++i) {
        toneRamp_[i] = toneCoefficient_.getNextValue();
        mixRamp_[i] = mix_.getNextValue();
        gainRamp_[i] = gain_.getNextValue();
    }
    for (int ch = 0; ch < channels; ++ch) {
        auto* out = buffer.getWritePointer(ch);
        const auto* dry = dry_.getReadPointer(ch);
        auto& tone = tone_[static_cast<std::size_t>(ch)];
        auto& blocker = dcBlockers_[static_cast<std::size_t>(ch)];
        for (int i = 0; i < samples; ++i) {
            const auto k = static_cast<std::size_t>(i);
            // The curve's asymmetry adds DC under the signal; the blocker takes it out.
            const float wet = tone.process(blocker.process(out[i], dcPole_), toneRamp_[k]);
            out[i] = gainRamp_[k] * (mixRamp_[k] * wet + (1.0F - mixRamp_[k]) * dry[i]);
        }
    }
}

} // namespace demos
