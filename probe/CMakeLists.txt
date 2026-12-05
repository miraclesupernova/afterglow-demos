# The licence probe: the demos' licensing from the command line, with no host and no audio. It
# runs the plugins' seller config (common/Source/DemoInfo.cpp) and the SDK's LicenseController
# against the config's API, and prints what each demo's licence screen would say. Off by
# default: -DAFTERGLOW_DEMOS_BUILD_PROBE=ON.
# NEEDS_CURL: on Linux, afterglow_juce refuses to build without curl (as the plugins do).
juce_add_console_app(afterglow_demos_probe PRODUCT_NAME "Afterglow demos probe" NEEDS_CURL TRUE)
target_sources(afterglow_demos_probe PRIVATE
    Source/Probe.cpp
    ${PROJECT_SOURCE_DIR}/common/Source/DemoInfo.cpp
    ${PROJECT_SOURCE_DIR}/common/Source/LicenceHints.cpp)
target_include_directories(afterglow_demos_probe PRIVATE ${PROJECT_SOURCE_DIR}/common/Source)
# One binary for the three products: its pluginConfig() (Probe.cpp) takes the product the
# probe was asked about, where each plugin's has its own compiled in.
target_compile_definitions(afterglow_demos_probe PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_STANDALONE_APPLICATION=1
    JucePlugin_Name="probe"
    JucePlugin_VersionString="${PROJECT_VERSION}"
    DEMOS_MODE="${AFTERGLOW_DEMOS_MODE}"
    DEMOS_API="${AFTERGLOW_DEMOS_API}"
    DEMOS_ACCOUNT="${AFTERGLOW_DEMOS_ACCOUNT}"
    DEMOS_KEY="${AFTERGLOW_DEMOS_KEY}"
    DEMOS_SIGNING_KEYS="${AFTERGLOW_DEMOS_SIGNING_KEYS}"
    DEMOS_PORTAL="${AFTERGLOW_DEMOS_PORTAL}"
    DEMOS_RELEASE_DATE="${AFTERGLOW_DEMOS_RELEASE_DATE}"
    EMBERLINE_PRODUCT="${AFTERGLOW_DEMOS_EMBERLINE_PRODUCT}"
    WIDEFIELD_PRODUCT="${AFTERGLOW_DEMOS_WIDEFIELD_PRODUCT}"
    LONGSHADOW_PRODUCT="${AFTERGLOW_DEMOS_LONGSHADOW_PRODUCT}")
target_link_libraries(afterglow_demos_probe
    PRIVATE afterglow_juce juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
afterglow_demos_werror(afterglow_demos_probe)
