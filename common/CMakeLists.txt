# The code every demo shares: its seller config (pluginConfig()), the licensed processor, the
# licence strip and hints, the editor and the look. An INTERFACE library, so its sources are
# compiled into each plugin with that plugin's product and buy link.
add_library(afterglow_demos_common INTERFACE)
target_sources(afterglow_demos_common INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/DemoConfig.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/DemoEditor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/DemoInfo.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/DemoLook.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/LicenceBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/LicenceHints.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/LicenceScreen.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/LicensedProcessor.cpp)
target_include_directories(afterglow_demos_common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Source)

# The pure tests: release dates, the filters, the effects' arithmetic, with no JUCE.
if(AFTERGLOW_DEMOS_BUILD_TESTS)
    add_executable(afterglow_demos_tests tests/demos_test.cpp)
    target_include_directories(afterglow_demos_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${PROJECT_SOURCE_DIR}/emberline/Source
        ${PROJECT_SOURCE_DIR}/widefield/Source
        ${PROJECT_SOURCE_DIR}/longshadow/Source)
    if(MSVC)
        target_compile_options(afterglow_demos_tests PRIVATE /W4 /WX)
    else()
        target_compile_options(afterglow_demos_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion
                               -Wshadow -Werror)
    endif()
    add_test(NAME afterglow_demos_tests COMMAND afterglow_demos_tests)

    # The JUCE tests: each effect's audio (EmberlineDsp, WidefieldDsp, LongshadowDsp) and the
    # licence hints (LicenceHints.cpp), in a console app.
    # NEEDS_CURL: on Linux, afterglow_juce refuses to build without curl (as the plugins do).
    juce_add_console_app(afterglow_demos_juce_tests PRODUCT_NAME "Afterglow demos tests" NEEDS_CURL TRUE)
    target_sources(afterglow_demos_juce_tests PRIVATE
        tests/juce_test.cpp
        Source/LicenceHints.cpp
        Source/LicenceScreen.cpp
        ${PROJECT_SOURCE_DIR}/emberline/Source/EmberlineDsp.cpp
        ${PROJECT_SOURCE_DIR}/widefield/Source/WidefieldDsp.cpp
        ${PROJECT_SOURCE_DIR}/longshadow/Source/LongshadowDsp.cpp)
    target_include_directories(afterglow_demos_juce_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${PROJECT_SOURCE_DIR}/emberline/Source
        ${PROJECT_SOURCE_DIR}/widefield/Source
        ${PROJECT_SOURCE_DIR}/longshadow/Source)
    target_compile_definitions(afterglow_demos_juce_tests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Name="tests"
        JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(afterglow_demos_juce_tests
        PRIVATE afterglow_juce juce::juce_audio_processors juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    afterglow_demos_werror(afterglow_demos_juce_tests)
    add_test(NAME afterglow_demos_juce_tests COMMAND afterglow_demos_juce_tests)
endif()
