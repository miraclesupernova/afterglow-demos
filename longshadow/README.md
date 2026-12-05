# Longshadow

A delay set in milliseconds, free of tempo: time, feedback, damping in the feedback path, a stereo spread and a mix.

**How it's sold:** A monthly subscription with rent-to-own: after 12 payments the licence is the buyer's for good. When a subscription lapses, the plugin says so and offers the customer portal to renew; after renewing, Check now on the licence screen turns it back on at once, and a renewal made while the plugin was closed works at its next launch.

The licensing is `../common`'s; this folder holds the effect (`LongshadowDsp`) and its parameters (`LongshadowProcessor`).
`DelayMath.h` is the delay-time arithmetic. Both are tested in `../common/tests`.

Build it with the others (see the README at the top), or alone:

```sh
cmake --build --preset dev --target Longshadow_All Longshadow_CLAP
```
