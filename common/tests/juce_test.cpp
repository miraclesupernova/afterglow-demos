// Tests for the demos' JUCE code: each effect's audio (every parameter ramps; Emberline's dry
// and wet line up at the latency it reports), the hint beside the licence headline, and when the
// licence screen opens and closes by itself. No
// framework, like demos_test.cpp: each check prints what failed, and main() returns 1.
#include "EmberlineDsp.h"
#include "LicenceHints.h"
#include "LicenceScreen.h"
#include "LongshadowDsp.h"
#include "WidefieldDsp.h"

#include <cstdio>

// The SDK's hook, which a plugin defines; the hints never call it.
afterglow::juce_adapter::PluginConfig afterglow::juce_adapter::pluginConfig() {
    return {};
}

namespace {

int failures = 0;

void check(bool ok, const juce::String& what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.toRawUTF8());
        ++failures;
    }
}

constexpr double kRate = 48000.0;
constexpr int kBlock = 256;

/// The largest step between neighbouring output samples once a 40 Hz stereo tone has run for
/// a while with before, across the block where the settings become after (60 blocks in, where
/// the tone is near its peak, not crossing zero). A parameter that jumps shows as a step far
/// larger than the tone's own.
template <typename Dsp, typename Settings, typename Prepare>
float largestStep(Prepare prepare, const Settings& before, const Settings& after) {
    Dsp dsp;
    prepare(dsp, before);
    juce::AudioBuffer<float> buffer(2, kBlock);
    std::array<float, 2> last{};
    float largest = 0.0F;
    int n = 0;
    for (int b = 0; b < 100; ++b) {
        for (int i = 0; i < kBlock; ++i, ++n) {
            const double phase = juce::MathConstants<double>::twoPi * 40.0 * n / kRate;
            // Faded in over 0.1 s: a tone that starts abruptly clicks, and the click repeats.
            const double level = 0.25 * std::fmin(1.0, n / (0.1 * kRate));
            buffer.setSample(0, i, static_cast<float>(level * std::sin(phase)));
            buffer.setSample(1, i, static_cast<float>(level * std::sin(phase + 1.0)));
        }
        dsp.process(buffer, b < 60 ? before : after);
        for (int ch = 0; ch < 2; ++ch) {
            for (int i = 0; i < kBlock; ++i) {
                const float y = buffer.getSample(ch, i);
                if (b >= 59) { // the block before the change, the change, and after
                    largest = std::fmax(largest, std::fabs(y - last[static_cast<std::size_t>(ch)]));
                }
                last[static_cast<std::size_t>(ch)] = y;
            }
        }
    }
    return largest;
}

/// Each change of one parameter from before to after steps no more than the tone does at
/// either setting.
template <typename Dsp, typename Settings, typename Prepare>
void ramps(const char* effect, Prepare prepare, const Settings& before,
           const std::vector<std::pair<const char*, Settings>>& changes) {
    for (const auto& [name, after] : changes) {
        const float steady = std::fmax(largestStep<Dsp>(prepare, before, before),
                                       largestStep<Dsp>(prepare, after, after));
        const float changing = largestStep<Dsp>(prepare, before, after);
        check(changing <= steady * 1.5F + 0.005F, juce::String(effect) + ": " + name +
                                                      " ramps (step " + juce::String(changing) +
                                                      ", steady " + juce::String(steady) + ")");
    }
}

void emberlineRamps() {
    using demos::EmberlineSettings;
    const auto prepare = [](demos::EmberlineDsp& d, const EmberlineSettings& s) {
        d.prepare(kRate, kBlock, 2, s);
    };
    const EmberlineSettings dry{0.0F, 0.0F, 20000.0F, 0.0F, 0.0F};
    auto wet = dry;
    wet.mix = 1.0F;
    auto louder = dry;
    louder.outputDb = 12.0F;
    ramps<demos::EmberlineDsp>("Emberline", prepare, dry, {{"mix", wet}, {"output", louder}});
    auto driven = wet;
    driven.driveDb = 24.0F;
    ramps<demos::EmberlineDsp>("Emberline", prepare, wet, {{"drive", driven}});
    auto warm = driven;
    warm.warmth = 1.0F;
    auto dark = driven;
    dark.toneHz = 1000.0F;
    ramps<demos::EmberlineDsp>("Emberline", prepare, driven, {{"warmth", warm}, {"tone", dark}});
}

void widefieldRamps() {
    using demos::WidefieldSettings;
    const auto prepare = [](demos::WidefieldDsp& d, const WidefieldSettings& s) {
        d.prepare(kRate, kBlock, s);
    };
    const WidefieldSettings base{1.0F, 20.0F, 0.0F};
    auto width = base, monoBelow = base, output = base;
    width.width = 2.0F;
    monoBelow.monoBelowHz = 500.0F;
    output.outputDb = 12.0F;
    ramps<demos::WidefieldDsp>("Widefield", prepare, base,
                               {{"width", width}, {"mono below", monoBelow}, {"output", output}});
}

void longshadowRamps() {
    using demos::LongshadowSettings;
    const auto prepare = [](demos::LongshadowDsp& d, const LongshadowSettings& s) {
        d.prepare(kRate, kBlock, 2, s);
    };
    // 112.5 ms is four and a half cycles of the tone: the repeat is its opposite, so a jump
    // between dry and wet, or in what feeds back, is as large as it gets.
    const LongshadowSettings dry{112.5F, 0.0F, 16000.0F, 0.0F, 0.0F};
    auto wet = dry;
    wet.mix = 1.0F;
    ramps<demos::LongshadowDsp>("Longshadow", prepare, dry, {{"mix", wet}});
    auto time = wet, feedback = wet, damping = wet, spread = wet;
    time.timeMs = 200.0F;
    feedback.feedback = 0.9F;
    damping.dampingHz = 800.0F;
    spread.spread = 1.0F;
    ramps<demos::LongshadowDsp>(
        "Longshadow", prepare, wet,
        {{"time", time}, {"feedback", feedback}, {"damping", damping}, {"spread", spread}});
}

/// Where an impulse comes out of Emberline: the index of the largest output sample.
int emberlinePeak(const demos::EmberlineSettings& s, int& latency) {
    demos::EmberlineDsp dsp;
    dsp.prepare(kRate, kBlock, 1, s);
    latency = dsp.latency();
    juce::AudioBuffer<float> buffer(1, kBlock);
    buffer.clear();
    buffer.setSample(0, 0, 0.01F);
    dsp.process(buffer, s);
    int peak = 0;
    for (int i = 1; i < kBlock; ++i) {
        if (buffer.getSample(0, i) > buffer.getSample(0, peak)) {
            peak = i;
        }
    }
    return peak;
}
void emberlineLatency() {
    int latency = 0;
    const int dry = emberlinePeak({0.0F, 0.0F, 20000.0F, 0.0F, 0.0F}, latency);
    check(latency > 0, "Emberline reports the oversampler's latency");
    check(dry == latency, "Emberline's dry signal comes out at the latency (at " +
                              juce::String(dry) + ", latency " + juce::String(latency) + ")");
    const int wet = emberlinePeak({0.0F, 0.0F, 20000.0F, 1.0F, 0.0F}, latency);
    check(wet == latency, "Emberline's wet signal comes out at the latency (at " +
                              juce::String(wet) + ", latency " + juce::String(latency) + ")");
}

// The hints: what each model offers in each state (LicenceHints.cpp).

using afterglow::LicenseState;
using afterglow::juce_adapter::View;
using demos::Model;

constexpr std::int64_t kReleased = 1796428800; // 2026-12-05

View viewOf(LicenseState state) {
    View v;
    v.snapshot.state = state;
    return v;
}

demos::Offer offer(Model model, const View& v) {
    return demos::offerFor(model, v, "Emberline", "1.0.0", kReleased);
}

void hints() {
    auto badConfig = viewOf(LicenseState::Unlicensed);
    badConfig.last.code = "BAD_CONFIG";
    const auto bad = offer(Model::Perpetual, badConfig);
    check(bad.hint.contains("no seller configured") && !bad.buy,
          "a build with no seller says so, and offers no purchase");

    const auto unlicensed = offer(Model::Perpetual, viewOf(LicenseState::Unlicensed));
    check(unlicensed.buy && unlicensed.hint.contains("trial"),
          "unlicensed Emberline offers the trial and the purchase");
    check(offer(Model::Perpetual, viewOf(LicenseState::Trial)).buy, "a trial offers the purchase");

    auto trialEnded = viewOf(LicenseState::Expired);
    trialEnded.claims = afterglow::Claims{};
    trialEnded.claims->trial = true;
    const auto ended = offer(Model::Perpetual, trialEnded);
    check(ended.buy && !ended.renew && ended.hint.contains("trial has ended"),
          "an ended trial offers the purchase");
    auto expired = viewOf(LicenseState::Expired);
    expired.claims = afterglow::Claims{};
    const auto stale = offer(Model::Perpetual, expired);
    check(!stale.buy && !stale.renew && stale.hint.contains("Check now"),
          "a bought licence past its offline time points to the SDK's Check now, not a purchase");

    const auto lapsed = offer(Model::Subscription, expired);
    check(lapsed.renew && !lapsed.buy && lapsed.hint.contains("Check now"),
          "a lapsed subscription offers the portal to renew, and points to Check now");
    const auto subscribed = offer(Model::Subscription, viewOf(LicenseState::Licensed));
    check(!subscribed.renew && !subscribed.buy && subscribed.hint.contains("yours for good"),
          "a running subscription offers nothing and explains rent-to-own");

    // The licence's own subscription claims, dated by the View's clock.
    auto paid = viewOf(LicenseState::Licensed);
    paid.nowUnix = kReleased;
    paid.claims = afterglow::Claims{};
    paid.claims->subscription = true;
    paid.claims->paidThrough = kReleased + 10 * 86400;
    const auto paidOffer = offer(Model::Subscription, paid);
    check(paidOffer.hint.contains("paid until") && !paidOffer.renew,
          "a paid subscription says until when, and offers nothing");
    auto unpaid = paid;
    unpaid.claims->paidThrough = kReleased - 86400;
    const auto unpaidOffer = offer(Model::Subscription, unpaid);
    check(unpaidOffer.renew && unpaidOffer.hint.contains("isn't paid"),
          "a subscription past its paid period, still in grace, offers the portal");
    auto owned = paid;
    owned.claims->owned = true;
    const auto ownedOffer = offer(Model::Subscription, owned);
    check(ownedOffer.hint.contains("yours for good") && !ownedOffer.renew &&
              !ownedOffer.hint.contains("paid until"),
          "rent-to-own completed says the plugin is the buyer's for good");

    auto borrowed = viewOf(LicenseState::FloatingLeased);
    borrowed.borrowHeldUntil = kReleased + 86400;
    check(offer(Model::Floating, borrowed).hint.contains("borrowed"), "a borrowed seat says so");
    check(offer(Model::Floating, viewOf(LicenseState::FloatingLeased)).hint.contains("Borrow it"),
          "a leased seat offers borrowing");
    check(offer(Model::Floating, viewOf(LicenseState::FloatingLeaseLost)).hint.contains("No seat"),
          "a lost seat says how long the plugin keeps playing");

    auto outOfUpdates = viewOf(LicenseState::Licensed);
    outOfUpdates.claims = afterglow::Claims{};
    outOfUpdates.claims->updatesUntil = kReleased - 1;
    const auto old = offer(Model::Perpetual, outOfUpdates);
    check(old.hint.contains("after your licence's updates ended") && !old.buy,
          "a build released after the licence's updates says so, and still plays");
    auto covered = outOfUpdates;
    covered.claims->updatesUntil = kReleased;
    check(!offer(Model::Perpetual, covered).hint.contains("updates ended"),
          "a build released on the last covered day is covered");
}

} // namespace

/// When the licence screen opens and closes by itself (LicenceScreen.h).
static void licenceScreen() {
    using demos::LicenceScreenRule;
    using Step = LicenceScreenRule::Step;
    using S = afterglow::LicenseState;
    const auto at = [](S state) { return afterglow::Snapshot{state, 0}; };
    {
        // The customer's path: no licence opens it, Start trial closes it.
        LicenceScreenRule rule;
        check(rule.next(at(S::Loading), false) == Step::Stay, "loading leaves the screen alone");
        check(rule.next(at(S::Unlicensed), false) == Step::Open, "no licence opens the screen");
        check(rule.next(at(S::Trial), true) == Step::Close, "a started trial closes it");
        check(rule.next(at(S::Trial), false) == Step::Stay, "and nothing reopens it");
    }
    for (const auto playing : {S::Licensed, S::FloatingLeased, S::GracePeriod}) {
        LicenceScreenRule rule;
        rule.next(at(S::Unlicensed), false);
        check(rule.next(at(playing), true) == Step::Close,
              "an activation or a seat closes the screen it opened");
    }
    {
        // Opened by hand while licensed: checking again keeps it open.
        LicenceScreenRule rule;
        check(rule.next(at(S::Licensed), false) == Step::Stay, "a licence opens nothing");
        check(rule.next(at(S::Licensed), true) == Step::Stay, "a check while open stays open");
    }
    {
        // Back while unlicensed works: the screen opens itself only once.
        LicenceScreenRule rule;
        rule.next(at(S::Unlicensed), false);
        check(rule.next(at(S::Expired), false) == Step::Stay, "it opens itself only once");
        // Licensed again with the screen closed: nothing to close.
        check(rule.next(at(S::Licensed), false) == Step::Stay, "a closed screen stays closed");
    }
    {
        // Removing the licence by hand opens nothing (it already opened, or never needed to)
        // and a new activation then closes the screen the customer opened.
        LicenceScreenRule rule;
        rule.next(at(S::Licensed), false);
        check(rule.next(at(S::Unlicensed), true) == Step::Stay, "removing keeps the screen open");
        check(rule.next(at(S::Licensed), true) == Step::Close, "activating again closes it");
    }
}

int main() {
    emberlineRamps();
    widefieldRamps();
    longshadowRamps();
    emberlineLatency();
    hints();
    licenceScreen();
    if (failures == 0) {
        std::printf("ok: the demos' JUCE code\n");
    }
    return failures == 0 ? 0 : 1;
}
