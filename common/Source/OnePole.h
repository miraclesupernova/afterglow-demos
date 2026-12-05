/// @file OnePole.h
/// One-pole filters: a low-pass (Emberline's tone, Longshadow's damping) and a DC blocker
/// (after Emberline's curve). No JUCE, so the tests build them on their own; real-time safe.
#pragma once

#include <cmath>

namespace demos {

/// The feedback coefficient for a one-pole low-pass at cutoffHz: 0 passes everything, values
/// towards 1 filter harder. Clamped below Nyquist.
inline float onePoleCoefficient(float cutoffHz, double sampleRate) noexcept {
    constexpr double kTwoPi = 6.283185307179586;
    const double nyquist = sampleRate * 0.5;
    const double fc =
        cutoffHz < 1.0F ? 1.0 : (cutoffHz > nyquist * 0.99 ? nyquist * 0.99 : cutoffHz);
    return static_cast<float>(std::exp(-kTwoPi * fc / sampleRate));
}

/// One channel's filter state.
struct OnePole {
    float state = 0.0F;

    float process(float x, float coefficient) noexcept {
        state = x + coefficient * (state - x);
        return state;
    }
    void reset() noexcept { state = 0.0F; }
};

/// The pole of a DC blocker cutting below cutoffHz: just under 1, so only the lowest
/// frequencies go.
inline float dcBlockerCoefficient(float cutoffHz, double sampleRate) noexcept {
    constexpr double kTwoPi = 6.283185307179586;
    return static_cast<float>(std::exp(-kTwoPi * cutoffHz / sampleRate));
}

/// A first-order high-pass at a few hertz: an asymmetric curve adds DC under any signal, and
/// DC wastes headroom and thumps when the plugin is bypassed.
struct DcBlocker {
    float lastIn = 0.0F;
    float lastOut = 0.0F;

    float process(float x, float pole) noexcept {
        lastOut = x - lastIn + pole * lastOut;
        lastIn = x;
        return lastOut;
    }
    void reset() noexcept { lastIn = lastOut = 0.0F; }
};

} // namespace demos
