// The demos' editor.
#include "DemoEditor.h"

namespace demos {

DemoEditor::DemoEditor(LicensedProcessor& owner, EditorSpec spec)
    : AudioProcessorEditor(owner), look_(spec.branding), license_(owner.license()),
      bar_(owner.license(), spec.model, spec.tagline), activation_(owner.license()) {
    for (const auto& knob : spec.knobs) {
        auto* parameter = owner.parameters().getParameter(knob.parameterId);
        jassert(parameter != nullptr); // a knob names a parameter of the layout
        if (parameter == nullptr) {
            continue;
        }
        auto control = std::make_unique<Control>();
        control->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 20);
        control->attachment =
            std::make_unique<juce::SliderParameterAttachment>(*parameter, control->slider);
        control->label.setText(knob.label, juce::dontSendNotification);
        control->label.setFont(look_.uiFont(13.0F, 500));
        control->label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(control->slider);
        addAndMakeVisible(control->label);
        controls_.push_back(std::move(control));
    }
    bar_.onLicenceClicked = [this] { showLicence(!licenceShowing_); };
    bar_.setOnFeedback(spec.onFeedback);
    addAndMakeVisible(bar_);
    activation_.setBranding(spec.branding);
    addChildComponent(activation_);
    // After the children are added, so that setting the look tells each of them: the knobs'
    // value boxes copy their colours from it when told, and the strip its type. Set before,
    // the boxes would keep JUCE's default colours.
    setLookAndFeel(&look_);
    license_.addChangeListener(this);
    // Tall enough that the licence screens, under the strip and an 8px margin, get the SDK's
    // default height (500) and well over its minimum (440x380).
    setSize(660, LicenceBar::kHeight + 8 + 500 + 8);
    changeListenerCallback(nullptr);
}

DemoEditor::~DemoEditor() {
    license_.removeChangeListener(this);
    setLookAndFeel(nullptr);
}

void DemoEditor::changeListenerCallback(juce::ChangeBroadcaster*) {
    switch (screenRule_.next(license_.view().snapshot, licenceShowing_)) {
    case LicenceScreenRule::Step::Open:
        showLicence(true);
        break;
    case LicenceScreenRule::Step::Close:
        showLicence(false);
        break;
    case LicenceScreenRule::Step::Stay:
        break;
    }
}

void DemoEditor::showLicence(bool show) {
    licenceShowing_ = show;
    activation_.setVisible(show);
    for (auto& c : controls_) {
        c->slider.setVisible(!show);
        c->label.setVisible(!show);
    }
    bar_.setLicenceShowing(show);
    repaint();
}

void DemoEditor::paint(juce::Graphics& g) {
    const auto& t = look_.theme();
    g.fillAll(t.bg);
    if (!licenceShowing_ && !knobsCard_.isEmpty()) {
        const auto card = knobsCard_.toFloat();
        g.setColour(t.surface);
        g.fillRoundedRectangle(card, t.radii.card);
        g.setColour(t.divider);
        g.drawRoundedRectangle(card.reduced(0.5F), t.radii.card, 1.0F);
    }
}

void DemoEditor::resized() {
    auto area = getLocalBounds();
    bar_.setBounds(area.removeFromTop(LicenceBar::kHeight));
    activation_.setBounds(area.reduced(8));
    knobsCard_ = {};
    if (controls_.empty()) {
        return;
    }
    // The knobs in a row on a card in the middle, each dial as wide as its share of the row
    // allows, up to 150: three knobs get big dials, five still fit.
    constexpr int kLabel = 22, kValue = 24, kPad = 24, kMaxDial = 150;
    const auto count = static_cast<int>(controls_.size());
    const auto cellWidth = (area.getWidth() - 2 * kPad - 2 * 16) / count;
    const auto dial = juce::jmin(cellWidth - 16, kMaxDial);
    knobsCard_ =
        area.withSizeKeepingCentre(area.getWidth() - 2 * kPad, kLabel + dial + kValue + 2 * kPad);
    auto row = knobsCard_.reduced(16, kPad);
    row = row.withSizeKeepingCentre(cellWidth * count, row.getHeight());
    for (auto& c : controls_) {
        auto cell = row.removeFromLeft(cellWidth).reduced(8, 0);
        c->label.setBounds(cell.removeFromTop(kLabel));
        c->slider.setBounds(cell);
    }
}

} // namespace demos
