# afterglow_demo_plugin(): one demo plugin as VST3, AU, CLAP and Standalone, wired to its
# product in the mode's config (DemoConfig.cmake) and to the shared code in common/.
#
#   afterglow_demo_plugin(Emberline
#       NAME "Emberline" CODE AgEm KEY EMBERLINE
#       CLAP_FEATURES audio-effect distortion
#       SOURCES Source/EmberlineProcessor.cpp ...)
#
# KEY names the config's AFTERGLOW_DEMOS_<KEY>_PRODUCT and AFTERGLOW_DEMOS_<KEY>_BUY. NO_TRIAL
# marks a product sold without a trial: the SDK's licence screen offers none
# (PluginConfig::offersTrial). With AFTERGLOW_DEMOS_BUILD_SHOTS, it adds <target>_Shots too
# (afterglow_demo_shots() below).
#
# AAX: JUCE builds it when given the AAX SDK (juce_set_aax_sdk_path before juce_add_plugin, and
# AAX in FORMATS); Pro Tools then needs the bundle signed with PACE's wraptool. The AAX SDK is
# Avid's, under its own licence, and is never part of this repository.

function(afterglow_demo_plugin target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "NO_TRIAL" "NAME;CODE;KEY" "CLAP_FEATURES;SOURCES")
    string(TOLOWER "${target}" id_suffix)
    if(arg_NO_TRIAL)
        set(trial 0)
    else()
        set(trial 1)
    endif()
    set(bundle_id "audio.afterglow.demos.${id_suffix}")

    juce_add_plugin(${target}
        VERSION ${PROJECT_VERSION}
        COMPANY_NAME "Miracle Supernova OÜ"
        COMPANY_WEBSITE "https://afterglow.audio"
        COMPANY_COPYRIGHT "Copyright (c) Miracle Supernova OÜ"
        PRODUCT_NAME "${arg_NAME}"
        BUNDLE_ID ${bundle_id}
        PLUGIN_MANUFACTURER_CODE Aftg
        PLUGIN_CODE ${arg_CODE}
        FORMATS VST3 AU Standalone
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        # The Standalone processes the audio input: the hardened runtime denies it without the
        # audio-input entitlement (Xcode signs with it; scripts/package-macos.sh signs other
        # builds with scripts/Standalone.entitlements), and macOS asks the user with the text.
        # The plug-ins run inside their host, under the host's entitlements, and need none.
        HARDENED_RUNTIME_ENABLED TRUE
        HARDENED_RUNTIME_OPTIONS com.apple.security.device.audio-input
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "${arg_NAME} processes the audio input you choose."
        # Linux: JUCE reaches https:// only through curl (afterglow_juce refuses to build without).
        NEEDS_CURL TRUE
        COPY_PLUGIN_AFTER_BUILD FALSE)
    clap_juce_extensions_plugin(TARGET ${target}
        CLAP_ID "${bundle_id}"
        CLAP_FEATURES ${arg_CLAP_FEATURES})

    target_sources(${target} PRIVATE ${arg_SOURCES})
    set(demo_definitions
        JUCE_WEB_BROWSER=0
        DEMOS_MODE="${AFTERGLOW_DEMOS_MODE}"
        DEMOS_API="${AFTERGLOW_DEMOS_API}"
        DEMOS_ACCOUNT="${AFTERGLOW_DEMOS_ACCOUNT}"
        DEMOS_KEY="${AFTERGLOW_DEMOS_KEY}"
        DEMOS_SIGNING_KEYS="${AFTERGLOW_DEMOS_SIGNING_KEYS}"
        DEMOS_PORTAL="${AFTERGLOW_DEMOS_PORTAL}"
        DEMOS_PRODUCT="${AFTERGLOW_DEMOS_${arg_KEY}_PRODUCT}"
        DEMOS_BUY="${AFTERGLOW_DEMOS_${arg_KEY}_BUY}"
        DEMOS_TRIAL=${trial}
        DEMOS_RELEASE_DATE="${AFTERGLOW_DEMOS_RELEASE_DATE}")
    target_compile_definitions(${target} PRIVATE ${demo_definitions} JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(${target}
        PRIVATE afterglow_demos_common afterglow_juce juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
               juce::juce_recommended_warning_flags)
    afterglow_demos_werror(${target})
    if(AFTERGLOW_DEMOS_BUILD_SHOTS)
        afterglow_demo_shots(${target} "${arg_NAME}" "${demo_definitions}" ${arg_SOURCES})
    endif()
endfunction()

# afterglow_demo_shots(<target> <name> <definitions> <sources>...): <target>_Shots, a console
# app that draws the plugin's editor to PNG files (shots/README.md). It compiles the plugin's
# own sources, with its definitions, as the probe compiles the seller config: not the plugin's
# shared code, whose JUCE settings a separate program can't see.
function(afterglow_demo_shots target name definitions)
    # NEEDS_CURL: on Linux, afterglow_juce refuses to build without curl (as the plugins do).
    juce_add_console_app(${target}_Shots PRODUCT_NAME "${target}_Shots" NEEDS_CURL TRUE)
    target_sources(${target}_Shots PRIVATE ${PROJECT_SOURCE_DIR}/shots/Source/Shots.cpp ${ARGN})
    target_compile_definitions(${target}_Shots PRIVATE
        ${definitions}
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Name="${name}"
        JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(${target}_Shots
        PRIVATE afterglow_demos_common afterglow_juce juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    afterglow_demos_werror(${target}_Shots)
endfunction()

# afterglow_demos_werror(<target>): warnings are errors in the demos' own sources compiled into
# <target>, never in JUCE's or the SDK's, which a target compiles too and which warn
# differently on other compilers and CPUs (JUCE's Opus code on ARM Linux, for one). A build
# with a newer compiler than ours still succeeds.
function(afterglow_demos_werror target)
    if(NOT AFTERGLOW_DEMOS_WARNINGS_AS_ERRORS OR MSVC)
        return()
    endif()
    file(GLOB_RECURSE own CONFIGURE_DEPENDS
        ${PROJECT_SOURCE_DIR}/common/*.cpp ${PROJECT_SOURCE_DIR}/emberline/*.cpp
        ${PROJECT_SOURCE_DIR}/widefield/*.cpp ${PROJECT_SOURCE_DIR}/longshadow/*.cpp
        ${PROJECT_SOURCE_DIR}/probe/*.cpp ${PROJECT_SOURCE_DIR}/shots/*.cpp)
    set_property(SOURCE ${own} TARGET_DIRECTORY ${target} APPEND PROPERTY COMPILE_OPTIONS -Werror)
endfunction()
