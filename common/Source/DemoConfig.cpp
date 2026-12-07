// The plugin's own product and buy link, from the compile definitions cmake/DemoPlugin.cmake
// sets per plugin. pluginConfig() is the SDK's hook (PluginConfig.h): every format of the
// plugin calls it.
#include "DemoInfo.h"

afterglow::juce_adapter::PluginConfig afterglow::juce_adapter::pluginConfig() {
    auto c = demos::sellerConfig(DEMOS_PRODUCT);
    c.offersTrial = DEMOS_TRIAL != 0; // Widefield and Longshadow are sold without a trial
    // The licence screen's Buy and Renew, and "Buy to update" when a trial is offered an update
    // (trials download no installers).
    c.buyUrl = DEMOS_BUY;
    return c;
}

juce::String demos::buyLink() {
    return DEMOS_BUY;
}
