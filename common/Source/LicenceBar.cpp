// The licence strip.
#include "LicenceBar.h"

#include "DemoInfo.h"
#include "DemoLook.h"

namespace demos {
namespace {
// The TEST badge's colours, on any theme: the checkout's.
const juce::Colour kTestBadge{0xFFFFB95AU}, kTestInk{0xFF2A1505U};
} // namespace

LicenceBar::LicenceBar(afterglow::juce_adapter::LicenseController& license, Model model,
                       juce::String tagline)
    : license_(license), model_(model), tagline_(std::move(tagline)) {
    hint_.setMinimumHorizontalScale(1.0F);
    headline_.setJustificationType(juce::Justification::centredLeft);
    // Up to two lines from the top: a lapsed subscription's hint needs both.
    hint_.setJustificationType(juce::Justification::topLeft);
    for (auto* l : {&headline_, &hint_}) {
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
    // The strip's one filled button: the skin fills the primary in the demo's accent.
    afterglow::juce_adapter::setButtonRole(buy_, afterglow::juce_adapter::ButtonRole::Primary);
    addAndMakeVisible(licence_);
    addChildComponent(feedback_);
    addChildComponent(buy_);
    addChildComponent(renew_);
    license_.addChangeListener(this);
    startTimer(60'000);
    refresh();
}

LicenceBar::~LicenceBar() {
    license_.removeChangeListener(this);
}

void LicenceBar::setOnFeedback(std::function<void()> onFeedback) {
    feedback_.setVisible(onFeedback != nullptr);
    feedback_.onClick = std::move(onFeedback);
    resized();
}

void LicenceBar::setLicenceShowing(bool showing) {
    licence_.setButtonText(showing ? "Back" : "Licence");
    licenceShowing_ = showing;
    refresh();
    repaint(); // the TEST badge follows it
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

void LicenceBar::lookAndFeelChanged() {
    const auto* look = dynamic_cast<DemoLook*>(&getLookAndFeel());
    if (look == nullptr) {
        return;
    }
    // The licence screen's type: the headline semibold, the hint quieter, as its own are.
    headline_.setFont(look->uiFont(15.0F, 600));
    hint_.setFont(look->uiFont(13.0F, 400));
    headline_.setColour(juce::Label::textColourId, look->theme().text);
    hint_.setColour(juce::Label::textColourId, look->theme().text2);
}

void LicenceBar::paint(juce::Graphics& g) {
    const auto* look = dynamic_cast<DemoLook*>(&getLookAndFeel());
    const auto t = look != nullptr ? look->theme() : afterglow::juce_adapter::Theme{};
    g.fillAll(t.field);
    auto area = getLocalBounds().reduced(16, 10);
    auto title = area.removeFromTop(26);
    g.setColour(t.text);
    g.setFont(look != nullptr ? look->uiFont(22.0F, 600)
                              : juce::Font(juce::FontOptions(22.0F, juce::Font::bold)));
    const juce::String name = JucePlugin_Name;
    g.drawText(name, title, juce::Justification::centredLeft);
    // Test builds say so, as the checkout does: nothing they activate is a real purchase. The
    // licence screen has the SDK's own mark: one is enough.
    if (modeName() == "test" && !licenceShowing_) {
        const auto badge =
            title
                .withX(title.getX() +
                       juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), name) + 12)
                .withWidth(48)
                .reduced(0, 4);
        g.setColour(kTestBadge);
        g.fillRoundedRectangle(badge.toFloat(), 8.0F);
        g.setColour(kTestInk);
        g.setFont(look != nullptr ? look->uiFont(12.0F, 600)
                                  : juce::Font(juce::FontOptions(12.0F, juce::Font::bold)));
        g.drawText("TEST", badge, juce::Justification::centred);
    }
    g.setColour(t.border);
    g.fillRect(getLocalBounds().removeFromBottom(1));
}

void LicenceBar::resized() {
    auto area = getLocalBounds().reduced(16, 10);
    auto title = area.removeFromTop(26);
    licence_.setBounds(title.removeFromRight(96));
    for (auto* b : {&feedback_, &buy_, &renew_}) {
        if (b->isVisible()) {
            title.removeFromRight(8);
            b->setBounds(title.removeFromRight(84));
        }
    }
    area.removeFromTop(4);
    headline_.setBounds(area.removeFromTop(20));
    hint_.setBounds(area.removeFromTop(kHintHeight));
}

} // namespace demos
