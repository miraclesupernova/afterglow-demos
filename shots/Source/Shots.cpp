// A demo's screenshots (../README.md): its own editor, in its own look, drawn to PNG files
// offscreen, with the licence where a command left it.
//
//   <Plugin>_Shots FOLDER [trial | activate SERIAL] [--remove]
//
// It makes the plugin's processor, starts it as a host would (prepareToPlay), runs the command
// on the plugin's real LicenseController, then draws the editor twice: the knobs, and the
// licence screen. Nothing opens a window. --remove takes the licence off this computer
// afterwards.
#include "DemoEditor.h"

#include <cstdio>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(); // the plugin's own

namespace {

using afterglow::juce_adapter::LicenseController;

bool waitFor(const std::function<bool()>& done, int timeoutMs) {
    const auto until = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(timeoutMs);
    while (!done() && juce::Time::getMillisecondCounter() < until) {
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    }
    return done();
}

/// Lets queued messages (the View, the change broadcasts) reach the editor.
void settle() {
    juce::MessageManager::getInstance()->runDispatchLoopUntil(300);
}

/// The component at twice its size, as a Retina screen shows it.
bool writePng(juce::Component& c, const juce::File& file) {
    const auto image = c.createComponentSnapshot(c.getLocalBounds(), true, 2.0F);
    file.deleteFile();
    juce::FileOutputStream out(file);
    const auto ok = out.openedOk() && juce::PNGImageFormat().writeImageToStream(image, out);
    std::printf("%s %s\n", ok ? "wrote" : "could not write", file.getFullPathName().toRawUTF8());
    return ok;
}

int usage() {
    std::fprintf(stderr, "usage: %s_Shots FOLDER [trial | activate SERIAL] [--remove]\n",
                 JucePlugin_Name);
    return 2;
}

/// Queues the command, if there is one, and waits for its answer. False for an unknown one.
bool run(LicenseController& c, const juce::StringArray& args) {
    if (args.size() < 3 || args[2] == "--remove") {
        return true;
    }
    if (args[2] == "trial") {
        c.startTrial({});
    } else if (args[2] == "activate" && args.size() > 3) {
        c.activate(args[3]);
    } else {
        return false;
    }
    waitFor([&c] { return !c.view().busy; }, 30'000);
    return true;
}

/// Draws the editor with the knobs, then with the licence screen.
bool draw(juce::AudioProcessor& processor, const juce::File& folder) {
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditorAndMakeActive());
    auto* demo = dynamic_cast<demos::DemoEditor*>(editor.get());
    if (demo == nullptr) {
        processor.editorBeingDeleted(editor.get());
        return false;
    }
    const auto name = juce::String(JucePlugin_Name).toLowerCase();
    demo->setVisible(true);
    settle();
    demo->showLicence(false);
    auto ok = writePng(*demo, folder.getChildFile(name + ".png"));
    demo->showLicence(true);
    settle();
    ok = writePng(*demo, folder.getChildFile(name + "-licence.png")) && ok;
    processor.editorBeingDeleted(demo); // as a host's wrapper does before deleting it
    return ok;
}

} // namespace

int main(int argc, char* argv[]) {
    const juce::StringArray args(argv, argc);
    if (args.size() < 2) {
        return usage();
    }
    const auto folder = juce::File::getCurrentWorkingDirectory().getChildFile(args[1]);
    if (!folder.createDirectory()) {
        std::fprintf(stderr, "can't make %s\n", folder.getFullPathName().toRawUTF8());
        return 1;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    int status = 0;
    {
        std::unique_ptr<juce::AudioProcessor> processor(createPluginFilter());
        processor->prepareToPlay(48'000.0, 512); // starts the licence, as in a host
        auto& demo = dynamic_cast<demos::LicensedProcessor&>(*processor);
        auto& license = demo.license();
        waitFor([&] { return license.view().snapshot.state != afterglow::LicenseState::Loading; },
                15'000);
        if (!run(license, args)) {
            return usage();
        }
        // The check after an activation (a floating seat's lease) may still be under way.
        waitFor([&] { return !license.ticking() && !license.view().busy; }, 30'000);
        const auto& view = license.view();
        std::printf("%s: %s\n", JucePlugin_Name,
                    afterglow::juce_adapter::headline(view, view.nowUnix).toRawUTF8());
        if (!draw(*processor, folder)) {
            status = 1;
        }
        if (args.contains("--remove")) {
            license.deactivate();
            waitFor([&] { return !license.view().busy; }, 30'000);
            std::printf("removed: %s\n",
                        license.view().last.code.empty() ? "ok" : license.view().last.code.c_str());
        }
        processor->releaseResources();
    } // the controller gives a floating seat back as it closes
    return status;
}
