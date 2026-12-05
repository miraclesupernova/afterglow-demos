// Each model's words. The SDK's headline says where the licence stands; these say what the
// customer can do about it, so a lapse or a lost seat is never a mystery. States a model has
// nothing to add for (loading, revoked) keep the tagline: the headline says it all.
#include "LicenceHints.h"

namespace demos {
namespace {

using afterglow::LicenseState;
using afterglow::juce_adapter::View;

juce::String date(std::int64_t unix) {
    return juce::Time(unix * 1000).toString(true, false);
}

bool inUse(LicenseState s) {
    return s == LicenseState::Licensed || s == LicenseState::GracePeriod;
}

Offer perpetual(const View& v, const juce::String& name) {
    const auto s = v.snapshot.state;
    if (s == LicenseState::Trial) {
        return {"A 14-day trial with every feature. Buy a licence to keep " + name +
                    " when it ends.",
                true, false};
    }
    if (s == LicenseState::Unlicensed) {
        return {"Start the 14-day trial, or buy a licence: it's yours for good, on up to "
                "two computers.",
                true, false};
    }
    if (s == LicenseState::Expired && v.claims && v.claims->trial) {
        return {"Your trial has ended. Buy a licence to keep using " + name + ".", true, false};
    }
    if (s == LicenseState::Expired) {
        return {"Connect to the internet, then choose Check now on the Licence screen.", false,
                false};
    }
    if (inUse(s)) {
        return {"Yours for good. " + name +
                    " checks in once a day and works offline for up to 14 days between checks.",
                false, false};
    }
    return {};
}

Offer floating(const View& v, const juce::String& name) {
    const auto s = v.snapshot.state;
    if (s == LicenseState::FloatingLeased && v.borrowHeldUntil > 0) {
        return {"The seat is borrowed: " + name + " works offline until the borrow ends.", false,
                false};
    }
    if (s == LicenseState::FloatingLeased) {
        return {"A shared seat: it goes back to the pool when you close " + name +
                    ". Borrow it to work offline.",
                false, false};
    }
    if (s == LicenseState::FloatingLeaseLost) {
        return {"No seat for now. A running " + name +
                    " keeps playing for two hours, then mutes when the transport stops.",
                false, false};
    }
    if (s == LicenseState::Unlicensed) {
        return {"Activate your serial to take a seat, or buy a licence your studio shares.", true,
                false};
    }
    return {};
}

Offer subscription(const View& v, const juce::String& name) {
    const auto s = v.snapshot.state;
    if (inUse(s) && v.ownedOutright()) {
        return {"Every payment is made: " + name + " is yours for good.", false, false};
    }
    if (inUse(s) && v.paidThroughUnix() > v.nowUnix) {
        return {"Subscribed monthly, paid until " + date(v.paidThroughUnix()) +
                    ". After the set number of payments " + name + " is yours for good.",
                false, false};
    }
    if (inUse(s) && v.isSubscription()) {
        return {"This month isn't paid yet: renew in your customer portal. " + name +
                    " keeps working for a few days meanwhile.",
                false, true};
    }
    if (inUse(s)) {
        return {"Subscribed monthly. After the set number of payments " + name +
                    " is yours for good.",
                false, false};
    }
    if (s == LicenseState::Expired) {
        return {"Your subscription has lapsed. Renew it in your customer portal: " + name +
                    " picks it up when it next opens, or at once with Check now on the Licence "
                    "screen.",
                false, true};
    }
    if (s == LicenseState::Unlicensed) {
        return {"Subscribe to use " + name + ", and own it after a set number of payments.", true,
                false};
    }
    return {};
}

} // namespace

Offer offerFor(Model model, const View& view, const juce::String& pluginName,
               const juce::String& version, std::int64_t releaseDateUnix) {
    if (view.last.code == "BAD_CONFIG") {
        return {"This build has no seller configured: see the README to build it with one.", false,
                false};
    }
    Offer offer = model == Model::Perpetual  ? perpetual(view, pluginName)
                  : model == Model::Floating ? floating(view, pluginName)
                                             : subscription(view, pluginName);
    // Coverage is an answer, not a lock: the build keeps playing, and the plugin says why an
    // update may cost something.
    if (!view.coversBuild(version.toStdString(), releaseDateUnix)) {
        offer.hint = "This version came out after your licence's updates ended. It plays; "
                     "newer versions need an upgrade.";
    }
    return offer;
}

} // namespace demos
