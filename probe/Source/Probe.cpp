// The licence probe (../CMakeLists.txt): one demo's licensing, from the command line.
//
//   afterglow_demos_probe emberline|widefield|longshadow [status|check|trial|activate
//   SERIAL|borrow|remove]
//
// It runs the controller the plugins run, on this computer's real licence folder, so what it
// activates the plugins see too. It prints the state, the SDK's headline and the demo's hint.
#include "DemoInfo.h"
#include "LicenceHints.h"

#include <afterglow_juce/afterglow_juce.h>
#include <cstdio>

namespace {

/// The product of the demo asked about: one binary probes all three.
std::string probedProduct;

using afterglow::juce_adapter::LicenseController;

bool waitFor(const std::function<bool()>& done, int timeoutMs) {
    const auto until = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(timeoutMs);
    while (!done() && juce::Time::getMillisecondCounter() < until) {
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    }
    return done();
}

struct Demo {
    const char* name;
    const char* title;
    const char* product;
    demos::Model model;
};

const Demo kDemos[] = {
    {"emberline", "Emberline", EMBERLINE_PRODUCT, demos::Model::Perpetual},
    {"widefield", "Widefield", WIDEFIELD_PRODUCT, demos::Model::Floating},
    {"longshadow", "Longshadow", LONGSHADOW_PRODUCT, demos::Model::Subscription}};

const char* stateName(afterglow::LicenseState s) {
    using afterglow::LicenseState;
    switch (s) {
    case LicenseState::Loading:
        return "Loading";
    case LicenseState::Unlicensed:
        return "Unlicensed";
    case LicenseState::Trial:
        return "Trial";
    case LicenseState::Licensed:
        return "Licensed";
    case LicenseState::GracePeriod:
        return "GracePeriod";
    case LicenseState::Expired:
        return "Expired";
    case LicenseState::Revoked:
        return "Revoked";
    case LicenseState::FloatingLeased:
        return "FloatingLeased";
    case LicenseState::FloatingLeaseLost:
        return "FloatingLeaseLost";
    }
    return "?";
}

int usage() {
    std::fprintf(stderr, "usage: afterglow_demos_probe emberline|widefield|longshadow "
                         "[status|check|trial|activate SERIAL|borrow|remove]\n");
    return 2;
}

/// Runs one command and waits for its answer. False for an unknown command.
bool run(LicenseController& c, const juce::StringArray& args) {
    const auto command = args.size() > 2 ? args[2] : juce::String("status");
    if (command == "trial") {
        c.startTrial({});
    } else if (command == "activate" && args.size() > 3) {
        c.activate(args[3]);
    } else if (command == "check") {
        c.checkNow();
    } else if (command == "borrow") {
        c.borrow(std::int64_t{7} * 24 * 60 * 60);
    } else if (command == "remove") {
        c.deactivate();
    } else if (command != "status") {
        return false;
    }
    waitFor([&c] { return !c.view().busy; }, 20'000);
    return true;
}

} // namespace

// The SDK's hook (PluginConfig.h), as each plugin's DemoConfig.cpp defines it, for the product
// the probe was asked about.
afterglow::juce_adapter::PluginConfig afterglow::juce_adapter::pluginConfig() {
    return demos::sellerConfig(probedProduct);
}

int main(int argc, char* argv[]) {
    const juce::StringArray args(argv, argc);
    const Demo* demo = nullptr;
    for (const auto& d : kDemos) {
        if (args.size() > 1 && args[1] == d.name) {
            demo = &d;
        }
    }
    if (demo == nullptr) {
        return usage();
    }
    probedProduct = demo->product;
    juce::ScopedJuceInitialiser_GUI juce;
    int status = 0;
    {
        LicenseController controller;
        controller.start();
        waitFor(
            [&] { return controller.view().snapshot.state != afterglow::LicenseState::Loading; },
            10'000);
        if (!run(controller, args)) {
            return usage();
        }
        const auto& v = controller.view();
        const auto now = juce::Time::currentTimeMillis() / 1000;
        std::printf("demo:     %s (%s mode)\n", demo->name, demos::modeName().toRawUTF8());
        std::printf("state:    %s\n", stateName(v.snapshot.state));
        std::printf("last:     %s\n", v.last.code.empty() ? "-" : v.last.code.c_str());
        std::printf("headline: %s\n", afterglow::juce_adapter::headline(v, now).toRawUTF8());
        std::printf("result:   %s\n", afterglow::juce_adapter::resultMessage(v).toRawUTF8());
        std::printf("details:  %s\n", afterglow::juce_adapter::detailsLine(v, now).toRawUTF8());
        std::printf("hint:     %s\n",
                    demos::offerFor(demo->model, v, demo->title, JucePlugin_VersionString,
                                    demos::releaseDateUnix())
                        .hint.toRawUTF8());
        status = afterglow::allowsNewSession(v.snapshot) ? 0 : 1;
    }
    return status;
}
