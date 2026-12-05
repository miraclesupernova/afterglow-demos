/// @file EmberlineCurve.h
/// Emberline's transfer curve: tanh soft clipping with a bias for even harmonics ("warmth"),
/// DC-corrected and normalised so a full-scale input stays near full scale. No JUCE.
#pragma once

#include <cmath>

namespace demos {

/// One sample through the curve. drive is a linear gain (1 to 16), warmth 0 to 1.
inline float emberline(float x, float drive, float warmth) noexcept {
    const float bias = 0.3F * warmth;
    const float shaped = std::tanh(drive * x + bias) - std::tanh(bias);
    return shaped / std::tanh(drive);
}

} // namespace demos
