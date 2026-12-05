/// @file DelayMath.h
/// Longshadow's arithmetic: delay times in samples and the spread between the channels. No
/// JUCE.
#pragma once

namespace demos {

/// The delay in samples for ms at sampleRate, kept within [1, maxSamples].
inline float delaySamples(float ms, double sampleRate, float maxSamples) noexcept {
    const auto samples = static_cast<float>(ms * 0.001 * sampleRate);
    return samples < 1.0F ? 1.0F : (samples > maxSamples ? maxSamples : samples);
}

/// The right channel's time: longer than the left's by spread (0 to 1, up to half again), so
/// the repeats move across the stereo field.
inline float spreadMs(float ms, float spread) noexcept {
    return ms * (1.0F + 0.5F * spread);
}

} // namespace demos
