/// @file DemoInfo.h
/// What a demo build knows about its seller: the SDK's config for one of the seller's products,
/// the mode, the buy link, the customer portal and the release date. From the mode's config
/// (cmake/DemoConfig.cmake), compiled in as definitions: DemoInfo.cpp holds the seller's
/// values, DemoConfig.cpp the plugin's own product and buy link.
#pragma once

#include <afterglow_juce/afterglow_juce.h>
#include <string>

namespace demos {

/// The SDK's config for productId, one of the seller's products: what pluginConfig() returns.
afterglow::juce_adapter::PluginConfig sellerConfig(const std::string& productId);

/// "test" or "live": the mode of the config the build was made with.
juce::String modeName();

/// The plugin's buy link on the hosted checkout; empty when the config has none.
juce::String buyLink();

/// The seller's customer portal, where buyers download, renew and manage computers; empty when
/// the config has none.
juce::String portalLink();

/// The release date compiled into the build, Unix seconds, for View::coversBuild().
std::int64_t releaseDateUnix();

} // namespace demos
