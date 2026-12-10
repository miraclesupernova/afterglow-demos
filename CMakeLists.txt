# Afterglow demo plugins: three small effects, each sold under a different licence model, built
# with JUCE and the Afterglow JUCE SDK.
#
#   Emberline   a soft saturator     node-locked, perpetual, with a 14-day trial
#   Widefield   a stereo widener     floating seats, with borrowing
#   Longshadow  a delay              a monthly subscription with rent-to-own
#
# Configure with -DAFTERGLOW_DEMOS_MODE=test (the default) or live: the build reads the
# committed public config for that mode (config/<mode>.cmake). The SDK comes from
# cmake/AfterglowSdk.cmake.
cmake_minimum_required(VERSION 3.24)

# The demos' version and the release date compiled into them, in one place: the packaging and
# release scripts read both from here, so the server and the plugin agree on what a licence
# covers.
project(afterglow_demos VERSION 1.0.0 LANGUAGES C CXX)
set(AFTERGLOW_DEMOS_RELEASE_DATE "2026-12-05")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(APPLE)
    enable_language(OBJCXX)
    # Universal binaries for the installers, unless the caller chose.
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
    endif()
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS the plugins run on")
endif()

option(AFTERGLOW_DEMOS_BUILD_TESTS "Build the tests of the demos' pure code" ON)
option(AFTERGLOW_DEMOS_BUILD_PROBE "Build the licence probe, a command-line check of the demos' licensing" OFF)
option(AFTERGLOW_DEMOS_BUILD_SHOTS "Build <Plugin>_Shots, which draw each plugin's editor to PNG files" OFF)
option(AFTERGLOW_DEMOS_WARNINGS_AS_ERRORS "Treat warnings in the demos' own code as errors" ON)

include(FetchContent)
# JUCE 9.0.6's release tarball, pinned by its SHA-256: the newest JUCE the SDK is tested
# against. JUCE has no CLAP format; clap-juce-extensions adds it, pinned by commit (it needs
# its git submodules).
FetchContent_Declare(JUCE
    URL https://github.com/juce-framework/JUCE/archive/refs/tags/9.0.6.tar.gz
    URL_HASH SHA256=103e6c9d5f17f19bc7b5485a890573609d326513aad4db6b045181f4936ef424)
FetchContent_Declare(clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG 6bde108329ff9fc24404b79b8b397261a75cf6a8 # 2026-11-06
    GIT_SUBMODULES_RECURSE TRUE)
FetchContent_MakeAvailable(JUCE clap_juce_extensions)

include(cmake/AfterglowSdk.cmake)
include(cmake/DemoConfig.cmake)
include(cmake/DemoPlugin.cmake)

if(AFTERGLOW_DEMOS_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(common)
add_subdirectory(emberline)
add_subdirectory(widefield)
add_subdirectory(longshadow)
if(AFTERGLOW_DEMOS_BUILD_PROBE)
    add_subdirectory(probe)
endif()
