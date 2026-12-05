// Tests for the demos' pure code: release dates, the one-pole filter and each effect's
// arithmetic. No JUCE and no framework: each check prints what failed, and main() returns 1.
#include "DelayMath.h"
#include "EmberlineCurve.h"
#include "MidSide.h"
#include "OnePole.h"
#include "ReleaseDate.h"

#include <cmath>
#include <cstdio>

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

bool near(float a, float b, float tolerance = 1e-5F) {
    return std::fabs(a - b) <= tolerance;
}

void releaseDates() {
    check(demos::parseReleaseDate("1970-01-01") == 0, "the epoch is 0");
    check(demos::parseReleaseDate("2026-12-05") == 1796428800, "2026-12-05 at 00:00 UTC");
    check(demos::parseReleaseDate("2024-02-29") == 1709164800, "a leap day");
    check(demos::parseReleaseDate("2026-13-01") == 0, "month 13 is no date");
    check(demos::parseReleaseDate("2026-1-05") == 0, "a short month is no date");
    check(demos::parseReleaseDate("") == 0, "empty is no date");
    check(demos::parseReleaseDate("2026-12-0x") == 0, "a letter is no date");
}

void onePole() {
    check(demos::onePoleCoefficient(1000.0F, 48000.0) > 0.0F, "a cutoff filters");
    check(demos::onePoleCoefficient(500.0F, 48000.0) > demos::onePoleCoefficient(5000.0F, 48000.0),
          "a lower cutoff filters harder");
    check(demos::onePoleCoefficient(1e9F, 48000.0) > 0.0F, "a cutoff past Nyquist is clamped");
    demos::OnePole f;
    float y = 0.0F;
    for (int i = 0; i < 48000; ++i) {
        y = f.process(1.0F, demos::onePoleCoefficient(1000.0F, 48000.0));
    }
    check(near(y, 1.0F, 1e-4F), "DC passes a low-pass");
}

void emberline() {
    check(near(demos::emberline(0.0F, 4.0F, 0.0F), 0.0F), "silence stays silent");
    check(near(demos::emberline(0.0F, 4.0F, 1.0F), 0.0F), "warmth adds no DC to silence");
    check(near(demos::emberline(1.0F, 8.0F, 0.0F), 1.0F), "full scale stays at full scale");
    check(near(demos::emberline(-0.5F, 4.0F, 0.0F), -demos::emberline(0.5F, 4.0F, 0.0F)),
          "without warmth the curve is odd (no even harmonics)");
    check(!near(demos::emberline(-0.5F, 4.0F, 1.0F), -demos::emberline(0.5F, 4.0F, 1.0F)),
          "warmth makes it asymmetric (even harmonics)");
    check(demos::emberline(10.0F, 16.0F, 1.0F) < 1.5F, "a hot input is held near full scale");
}

void dcBlocker() {
    // Warmth's asymmetry puts DC under a signal (only silence stays at zero): the blocker
    // after the curve takes it out, and leaves the audio alone.
    constexpr double kTwoPi = 6.283185307179586;
    constexpr int kRate = 48000;
    const float r = demos::dcBlockerCoefficient(10.0F, kRate);
    demos::DcBlocker blocker;
    double raw = 0.0;
    double rawSquares = 0.0;
    double blocked = 0.0;
    double blockedSquares = 0.0;
    for (int i = 0; i < 2 * kRate; ++i) {
        const auto x = static_cast<float>(0.5 * std::sin(kTwoPi * 220.0 * i / kRate));
        const float shaped = demos::emberline(x, 8.0F, 1.0F);
        const float y = blocker.process(shaped, r);
        if (i >= kRate) { // the second second: the blocker has settled
            raw += shaped;
            rawSquares += static_cast<double>(shaped) * shaped;
            blocked += y;
            blockedSquares += static_cast<double>(y) * y;
        }
    }
    check(std::fabs(raw / kRate) > 0.01, "warmth leaves DC under a signal");
    check(std::fabs(blocked / kRate) < 1e-3, "the blocker takes the DC out");
    const double dc = raw / kRate;
    const double audio = std::sqrt(rawSquares / kRate - dc * dc); // the curve's RMS without DC
    check(std::fabs(std::sqrt(blockedSquares / kRate) - audio) < audio * 0.01,
          "the blocker leaves the audio's level alone");
}

void midSide() {
    const auto ms = demos::toMidSide({0.8F, 0.2F});
    check(near(ms.mid, 0.5F) && near(ms.side, 0.3F), "mid and side of a pair");
    const auto same = demos::fromMidSide(ms.mid, ms.side, 1.0F);
    check(near(same.left, 0.8F) && near(same.right, 0.2F), "width 1 changes nothing");
    const auto mono = demos::fromMidSide(ms.mid, ms.side, 0.0F);
    check(near(mono.left, mono.right), "width 0 is mono");
    const auto wide = demos::fromMidSide(ms.mid, ms.side, 2.0F);
    check(near(wide.left - wide.right, 2.0F * (0.8F - 0.2F)), "width 2 doubles the difference");
}

void delay() {
    check(near(demos::delaySamples(1000.0F, 48000.0, 1e6F), 48000.0F), "a second at 48 kHz");
    check(near(demos::delaySamples(0.0F, 48000.0, 1e6F), 1.0F), "never shorter than a sample");
    check(near(demos::delaySamples(5000.0F, 48000.0, 96000.0F), 96000.0F),
          "never longer than the line");
    check(near(demos::spreadMs(400.0F, 0.0F), 400.0F), "no spread: the same time");
    check(near(demos::spreadMs(400.0F, 1.0F), 600.0F), "full spread: half again");
}

} // namespace

int main() {
    releaseDates();
    onePole();
    emberline();
    dcBlocker();
    midSide();
    delay();
    if (failures == 0) {
        std::printf("ok: the demos' pure code\n");
    }
    return failures == 0 ? 0 : 1;
}
