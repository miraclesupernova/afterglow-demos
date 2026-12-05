// The seller's values, from the compile definitions cmake/DemoPlugin.cmake sets: the same for
// every demo of the build. A value left empty makes the SDK say BAD_CONFIG.
#include "DemoInfo.h"

#include "ReleaseDate.h"

afterglow::juce_adapter::PluginConfig demos::sellerConfig(const std::string& productId) {
    afterglow::juce_adapter::PluginConfig c;
    c.api.accountId = DEMOS_ACCOUNT;
    c.api.productId = productId;
    c.api.publishableKey = DEMOS_KEY;
    // Every key GET /v1/signing_keys listed when the config was written, as "kid:base64url".
    for (const auto& item : juce::StringArray::fromTokens(DEMOS_SIGNING_KEYS, " ", "")) {
        const auto key =
            afterglow::parsePublicKey(item.upToFirstOccurrenceOf(":", false, false).toStdString(),
                                      item.fromFirstOccurrenceOf(":", false, false).toStdString());
        if (key) {
            c.api.keys.push_back(*key);
        }
    }
    c.apiBase = DEMOS_API;
    return c;
}

juce::String demos::modeName() {
    return DEMOS_MODE;
}

juce::String demos::portalLink() {
    return DEMOS_PORTAL;
}

std::int64_t demos::releaseDateUnix() {
    return parseReleaseDate(DEMOS_RELEASE_DATE);
}
