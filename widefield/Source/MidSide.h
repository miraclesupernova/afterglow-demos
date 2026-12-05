/// @file MidSide.h
/// Widefield's mid/side arithmetic. No JUCE.
#pragma once

namespace demos {

/// A stereo pair.
struct Stereo {
    float left;
    float right;
};

/// The mid (what both channels share) and the side (where they differ).
struct MidSide {
    float mid;
    float side;
};

/// A pair as mid and side.
inline MidSide toMidSide(Stereo s) noexcept {
    return {0.5F * (s.left + s.right), 0.5F * (s.left - s.right)};
}

/// Back to left and right, with the side scaled by width: 0 is mono, 1 unchanged, 2 twice as
/// wide.
inline Stereo fromMidSide(float mid, float side, float width) noexcept {
    return {mid + width * side, mid - width * side};
}

} // namespace demos
