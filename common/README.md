# common

The code the three demos share, compiled into each plugin with that plugin's product and buy link:

| File | What |
|---|---|
| `DemoConfig.cpp` | `pluginConfig()`, the SDK's hook, for the plugin's own product, and its buy link. |
| `DemoInfo.cpp` | The seller's side of the config: the account, publishable key, signing keys and API (`sellerConfig()`), the mode, the portal and the release date. |
| `LicensedProcessor` | The licensing around the audio: `PluginSession::prepare()` in `prepareToPlay`, the effect, then `LicenseGate::process()` on every block. Each demo subclasses it. |
| `LicenceBar` | The strip across the top: the SDK's `headline()`, the demo's hint, and the Licence, Buy and Renew buttons, with Feedback in a demo that takes it (Emberline). |
| `LicenceHints` | What each licence model says beside the headline (trial, borrowed seat, lapsed subscription), and the `coversBuild()` check. |
| `DemoEditor` | The knobs, or the SDK's `ActivationComponent` when the customer opens the licence screen. It opens by itself once when the licence doesn't let the plugin play. |
| `DemoLook` | The SDK's `SkinLookAndFeel` with knobs drawn to match. |
| `ReleaseDate.h`, `OnePole.h`, `Smoothing.h` | Pure code with no JUCE: the release date as Unix time, a one-pole low-pass and a DC blocker, how long a parameter takes to ramp. |

The tests in `tests/`: `demos_test.cpp` covers the pure code (release dates, the filters, each effect's arithmetic)
without JUCE; `juce_test.cpp` runs each effect's audio (every parameter ramps, Emberline's dry and wet line up at the
latency it reports) and each licence model's hints. They build with the demos unless `AFTERGLOW_DEMOS_BUILD_TESTS` is
off:

```sh
cmake --preset dev
cmake --build --preset dev --target afterglow_demos_tests afterglow_demos_juce_tests
ctest --preset dev
```
