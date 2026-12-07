// The licence strip.
#include "LicenceBar.h"

#include "DemoInfo.h"
#include "DemoLook.h"

namespace demos {

LicenceBar::LicenceBar(afterglow::juce_adapter::LicenseController& license, Model model,
                       juce::String tagline)
    : license_(license), model_(model), tagline_(std::move(tagline)) {
    headline_.setFont(juce::FontOptions(15.0F, juce::Font::bold));
    hint_.setFont(juce::FontOptions(13.0F));
    hint_.setMinimumHorizontalScale(1.0F);
    for (auto* l : {&headline_, &hint_}) {
        l->setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(*l);
    }
    licence_.onClick = [this] {
        if (onLicenceClicked) {
            onLicenceClicked();
        }
    };
    // Links open in the system browser: the checkout and the portal are web pages.
    buy_.onClick = [] { juce::URL(buyLink()).launchInDefaultBrowser(); };
    renew_.onClick = [] { juce::URL(portalLink()).launchInDefaultBrowser(); };
    buy_.setToggleState(true, juce::dontSendNotification); // the skin fills a toggled button
    buy_.setClickingTogglesState(false);
    addAndMakeVisible(licence_);
    addChildComponent(buy_);
    addChildComponent(renew_);
    license_.addChangeListener(this);
    startTimer(60'000);
    refresh();
}

LicenceBar::~LicenceBar() {
    license_.removeChangeListener(this);
}

void LicenceBar::setLicenceShowing(bool showing) {
    licence_.setButtonText(showing ? "Back" : "Licence");
    licenceShowing_ = showing;
    refresh();
}

void LicenceBar::refresh() {
    const auto& view = license_.view();
    const auto now = juce::Time::currentTimeMillis() / 1000;
    headline_.setText(afterglow::juce_adapter::headline(view, now), juce::dontSendNotification);
    const auto offer =
        offerFor(model_, view, JucePlugin_Name, JucePlugin_VersionString, releaseDateUnix());
    hint_.setText(offer.hint.isNotEmpty() ? offer.hint : tagline_, juce::dontSendNotification);
    // The licence screen has its own Buy (PluginConfig::buyUrl): one is enough.
    buy_.setVisible(offer.buy && buyLink().isNotEmpty() && !licenceShowing_);
    renew_.setVisible(offer.renew && portalLink().isNotEmpty());
    resized();
}

void LicenceBar::paint(juce::Graphics& g) {
    const auto* look = dynamic_cast<DemoLook*>(&getLookAndFeel());
    const auto& p = look != nullptr ? look->palette() : afterglow::juce_adapter::skin::kDark;
    g.fillAll(juce::Colour(p.surface));
    auto area = getLocalBounds().reduced(16, 10);
    auto title = area.removeFromTop(26);
    g.setColour(juce::Colour(p.text));
    g.setFont(juce::FontOptions(22.0F, juce::Font::bold));
    const juce::String name = JucePlugin_Name;
    g.drawText(name, title, juce::Justification::centredLeft);
    // Test builds say so, as the checkout does: nothing they activate is a real purchase.
    if (modeName() == "test") {
        const auto badge =
            title
                .withX(title.getX() +
                       juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), name) + 12)
                .withWidth(48)
                .reduced(0, 4);
        g.setColour(juce::Colour(p.testStripe));
        g.fillRoundedRectangle(badge.toFloat(), afterglow::juce_adapter::skin::kRadiusChip);
        g.setColour(juce::Colour(p.testInk));
        g.setFont(juce::FontOptions(12.0F, juce::Font::bold));
        g.drawText("TEST", badge, juce::Justification::centred);
    }
    g.setColour(juce::Colour(p.line));
    g.fillRect(getLocalBounds().removeFromBottom(1));
}

void LicenceBar::resized() {
    auto area = getLocalBounds().reduced(16, 10);
    auto title = area.removeFromTop(26);
    licence_.setBounds(title.removeFromRight(96));
    for (auto* b : {&buy_, &renew_}) {
        if (b->isVisible()) {
            title.removeFromRight(8);
            b->setBounds(title.removeFromRight(84));
        }
    }
    area.removeFromTop(4);
    headline_.setBounds(area.removeFromTop(20));
    hint_.setBounds(area.removeFromTop(20));
}

} // namespace demos
