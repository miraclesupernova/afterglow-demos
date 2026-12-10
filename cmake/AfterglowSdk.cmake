# Where the Afterglow JUCE SDK comes from: the one place its version is pinned.
#
# By default, a release archive of github.com/miraclesupernova/afterglow-juce, pinned by its
# SHA-256 from the release's SHA256SUMS. To try an unreleased SDK, pin a commit of the same
# repository instead with AFTERGLOW_SDK_GIT_COMMIT. To build against a checkout of the SDK on
# disk, pass -DFETCHCONTENT_SOURCE_DIR_AFTERGLOW=/path/to/afterglow-juce.

set(AFTERGLOW_SDK_VERSION "0.10.1" CACHE STRING "The Afterglow JUCE SDK release to build against")
set(AFTERGLOW_SDK_URL
    "https://github.com/miraclesupernova/afterglow-juce/releases/download/v${AFTERGLOW_SDK_VERSION}/afterglow-juce-${AFTERGLOW_SDK_VERSION}.tar.gz"
    CACHE STRING "The SDK's release archive")
# The archive's line in the release's SHA256SUMS.
set(AFTERGLOW_SDK_SHA256 "1e5c4cfdc9e863d3c6a68d2dc4b4edd1ed8a7bdbb7db064efcdca55067e726bf"
    CACHE STRING "The SDK archive's SHA-256")
# An unreleased SDK: a full commit hash of github.com/miraclesupernova/afterglow-juce. Set, it
# wins over the archive.
set(AFTERGLOW_SDK_GIT_COMMIT "" CACHE STRING "A commit of the SDK's repository to build against")

# CMake's regular expressions have no {n} counts: a SHA-256 is 64 hex digits, checked as two
# conditions. (Written as ^[0-9a-fA-F]{64}$, the pin could never match.)
string(LENGTH "${AFTERGLOW_SDK_SHA256}" _afterglow_sha_length)
if(_afterglow_sha_length EQUAL 64 AND AFTERGLOW_SDK_SHA256 MATCHES "^[0-9a-fA-F]+$")
    set(_afterglow_sha_pinned ON)
endif()

if(FETCHCONTENT_SOURCE_DIR_AFTERGLOW)
    message(STATUS "Afterglow SDK: ${FETCHCONTENT_SOURCE_DIR_AFTERGLOW}")
    FetchContent_Declare(afterglow URL "${AFTERGLOW_SDK_URL}")
elseif(AFTERGLOW_SDK_GIT_COMMIT)
    message(STATUS "Afterglow SDK: commit ${AFTERGLOW_SDK_GIT_COMMIT}")
    FetchContent_Declare(afterglow
        GIT_REPOSITORY https://github.com/miraclesupernova/afterglow-juce.git
        GIT_TAG ${AFTERGLOW_SDK_GIT_COMMIT})
elseif(_afterglow_sha_pinned)
    message(STATUS "Afterglow SDK: ${AFTERGLOW_SDK_VERSION}")
    FetchContent_Declare(afterglow
        URL "${AFTERGLOW_SDK_URL}"
        URL_HASH SHA256=${AFTERGLOW_SDK_SHA256})
else()
    message(FATAL_ERROR
        "The Afterglow SDK isn't pinned yet: set AFTERGLOW_SDK_SHA256 in cmake/AfterglowSdk.cmake "
        "to the archive's line in the release's SHA256SUMS, or pin a commit with "
        "-DAFTERGLOW_SDK_GIT_COMMIT=<full hash>.")
endif()
FetchContent_MakeAvailable(afterglow)

# The module compiles the whole SDK (0.3.0 and later): nothing else to link.
juce_add_module(${afterglow_SOURCE_DIR}/afterglow_juce)
