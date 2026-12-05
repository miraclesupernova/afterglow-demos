# Longshadow: a delay set in milliseconds, free of tempo. Sold as a monthly subscription with
# rent-to-own, so a lapse and a renewal reach the plugin.
afterglow_demo_plugin(Longshadow
    NAME "Longshadow"
    CODE AgLs
    KEY LONGSHADOW
    NO_TRIAL
    CLAP_FEATURES audio-effect delay stereo
    SOURCES Source/LongshadowProcessor.cpp Source/LongshadowDsp.cpp)
