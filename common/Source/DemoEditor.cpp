// The demos' editor.
#include "DemoEditor.h"

namespace demos {

DemoEditor::DemoEditor(LicensedProcessor& owner, EditorSpec spec)
    : AudioProcessorEditor(owner), license_(owner.license()),
      bar_(owner.license(), spec.model, spec.tagline), activation_(owner.license()) {
    setLookAndFeel(&look_);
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
        control->label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(control->slider);
        addAndMakeVisible(control->label);
        controls_.push_back(std::move(control));
    }
    bar_.onLicenceClicked = [this] { showLicence(!licenceShowing_); };
    addAndMakeVisible(bar_);
    addChildComponent(activation_);
    license_.addChangeListener(this);
    setSize(660, 420);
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
}

void DemoEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(look_.palette().bg));
}

void DemoEditor::resized() {
    auto area = getLocalBounds();
    bar_.setBounds(area.removeFromTop(92));
    activation_.setBounds(area.reduced(8));
    if (controls_.empty()) {
        return;
    }
    auto row = area.reduced(24).withSizeKeepingCentre(area.getWidth() - 48, 170);
    const auto width = row.getWidth() / static_cast<int>(controls_.size());
    for (auto& c : controls_) {
        auto cell = row.removeFromLeft(width).reduced(8, 0);
        c->label.setBounds(cell.removeFromTop(22));
        c->slider.setBounds(cell);
    }
}

} // namespace demos
