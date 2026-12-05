# The seller the demos are built for: the committed public config of one mode.
#
# AFTERGLOW_DEMOS_MODE picks config/test.cmake or config/live.cmake; AFTERGLOW_DEMOS_CONFIG
# points at another file written by scripts/setup.sh (another account, or another API). Every
# value is public: an account ID, product IDs, a publishable key, signing public keys, the
# API's address and the buy links. Unset values still configure: the plugins then show
# BAD_CONFIG, as any misconfigured build does.

set(AFTERGLOW_DEMOS_MODE "test" CACHE STRING "Which mode's config to build with: test or live")
set_property(CACHE AFTERGLOW_DEMOS_MODE PROPERTY STRINGS test live)
if(NOT AFTERGLOW_DEMOS_MODE MATCHES "^(test|live)$")
    message(FATAL_ERROR "AFTERGLOW_DEMOS_MODE is '${AFTERGLOW_DEMOS_MODE}': use test or live")
endif()
# Not cached unless given: switching the mode in a build folder switches the config with it.
if(NOT AFTERGLOW_DEMOS_CONFIG)
    set(AFTERGLOW_DEMOS_CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/config/${AFTERGLOW_DEMOS_MODE}.cmake")
endif()
if(NOT EXISTS "${AFTERGLOW_DEMOS_CONFIG}")
    message(FATAL_ERROR "No config at ${AFTERGLOW_DEMOS_CONFIG}: run scripts/setup.sh")
endif()
include("${AFTERGLOW_DEMOS_CONFIG}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AFTERGLOW_DEMOS_CONFIG}")

set(demos_missing "")
foreach(var ACCOUNT KEY SIGNING_KEYS EMBERLINE_PRODUCT WIDEFIELD_PRODUCT LONGSHADOW_PRODUCT)
    if(NOT AFTERGLOW_DEMOS_${var})
        list(APPEND demos_missing AFTERGLOW_DEMOS_${var})
    endif()
endforeach()
if(demos_missing)
    string(REPLACE ";" ", " demos_missing "${demos_missing}")
    message(WARNING
        "The ${AFTERGLOW_DEMOS_MODE} config (${AFTERGLOW_DEMOS_CONFIG}) has no values for: "
        "${demos_missing}. The plugins build, but say BAD_CONFIG until the seller runs "
        "scripts/setup.sh ${AFTERGLOW_DEMOS_MODE} and the config is committed.")
elseif(NOT AFTERGLOW_DEMOS_KEY MATCHES "^agpk_${AFTERGLOW_DEMOS_MODE}_")
    # A key of the other mode would answer NOT_FOUND for every product: say so here instead.
    message(FATAL_ERROR "${AFTERGLOW_DEMOS_CONFIG} holds a publishable key of another mode "
                        "(${AFTERGLOW_DEMOS_KEY}), not ${AFTERGLOW_DEMOS_MODE}: pass the "
                        "${AFTERGLOW_DEMOS_MODE} mode's config, or run scripts/setup.sh "
                        "${AFTERGLOW_DEMOS_MODE}")
else()
    message(STATUS "Afterglow demos: ${AFTERGLOW_DEMOS_MODE} mode, account "
                   "${AFTERGLOW_DEMOS_ACCOUNT}, at ${AFTERGLOW_DEMOS_API}")
endif()
if(NOT AFTERGLOW_DEMOS_API)
    set(AFTERGLOW_DEMOS_API "https://api.afterglow.audio")
endif()
