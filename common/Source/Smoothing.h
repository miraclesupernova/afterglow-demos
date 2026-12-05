/// @file Smoothing.h
/// How fast the demos' parameters follow the host. A parameter read once a block jumps at the
/// block's edge, which clicks under automation; each effect ramps every parameter towards its
/// new value instead, sample by sample (juce::SmoothedValue).
#pragma once

namespace demos {

/// The ramp's length: short enough to feel immediate, long enough not to click.
inline constexpr double kSmoothingSeconds = 0.02;

} // namespace demos
