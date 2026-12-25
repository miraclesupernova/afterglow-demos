# Emberline

A soft saturator. Drive pushes the signal into a tanh curve at twice the sample rate; warmth adds an asymmetric bias for even harmonics, and a DC blocker takes out the offset it leaves; then tone, mix and output. The oversampler's filters are linear-phase, the dry signal is delayed to match, and the delay is reported to the host.

**How it's sold:** Node-locked and perpetual, on up to two computers, with a 14-day trial. Offline licence files are allowed.

**Its look:** amber on deep indigo, Afterglow's own colours (`emberlineLook()` in `EmberlineProcessor.cpp`).

| During the trial | The licence screen, as a new customer finds it |
|---|---|
| ![Emberline's knobs under the licence strip, during its trial](docs/emberline.png) | ![Emberline's licence screen: activate a serial, start the free trial, or work offline](docs/emberline-licence.png) |

**Feedback:** the strip's Feedback button opens the SDK's form, where anyone using the plugin, with a licence or not, sends you a bug report or an idea. It is one member of the processor, `PluginFeedback feedback_`, and one call, `feedback_.open()`. Turn feedback on in your console first (**Settings > Account**): until then the form says it isn't available.

The licensing is `../common`'s; this folder holds the effect (`EmberlineDsp`) and its parameters (`EmberlineProcessor`).
`EmberlineCurve.h` is the transfer curve. Both are tested in `../common/tests`.

Build it with the others (see the README at the top), or alone:

```sh
cmake --build --preset dev --target Emberline_All Emberline_CLAP
```
