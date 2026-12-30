# Afterglow demo plugins

Three small audio effects, each sold under a different licence model through
[Afterglow](https://afterglow.audio), licensing for audio plugins. They are real, useful
effects, and they are also the worked example of the
[Afterglow JUCE SDK](https://github.com/miraclesupernova/afterglow-juce): each one shows how a
plugin activates, checks its licence, starts a trial, borrows a seat or handles a lapsed
subscription, using only the SDK's public API.

| Plugin | What it does | How it's sold |
|---|---|---|
| **Emberline** | A soft saturator: drive, warmth, tone, mix, output. | Node-locked and perpetual, on up to two computers, with a 14-day trial. |
| **Widefield** | A stereo widener that keeps the low end mono: width, mono below, output. | Floating seats: three computers at once, with a seat borrowable for up to 7 days offline. |
| **Longshadow** | A delay in milliseconds, free of tempo: time, feedback, damping, spread, mix. | A monthly subscription with rent-to-own: yours for good after 12 payments. |

Each builds as VST3, AU (macOS), CLAP and a standalone app, on macOS, Windows and Linux.

Each has a look of its own, set in a few lines with the SDK's `Branding`: the knobs, the licence strip and the SDK's
licence screen all draw in it.

| Plugin | The effect | The licence screen |
|---|---|---|
| **Emberline**, amber on deep indigo | ![Emberline's knobs under the licence strip, during its trial](emberline/docs/emberline.png) | ![Emberline's licence screen: activate a serial, start the free trial, or work offline](emberline/docs/emberline-licence.png) |
| **Widefield**, indigo on warm paper | ![Widefield's knobs under the licence strip, on a shared seat](widefield/docs/widefield.png) | ![Widefield's licence screen: the seat, with Give seat back and Borrow for 7 days](widefield/docs/widefield-licence.png) |
| **Longshadow**, soft amber on a darker night | ![Longshadow's knobs under the licence strip, subscribed and paid](longshadow/docs/longshadow.png) | ![Longshadow's licence screen: the subscription, paid until its date](longshadow/docs/longshadow-licence.png) |

There are two ways to use this repository:

- **[Try the plugins](#try-the-plugins)** as a buyer would: install them, start a trial, buy in test mode,
  activate and manage your licences. You need no Afterglow account.
- **[Build them for your own account](#build-them-for-your-own-account)** as a seller would: point the plugins at
  your own Afterglow account and watch licences, activations, borrowed seats and trials arrive in your dashboard.

## Try the plugins

These builds belong to a demo seller. They activate against that seller's Afterglow account, as any plugin you ship
activates against yours, and they run in test mode, where nothing is charged. You play the customer: you never need a
dashboard.

### 1. Install

Take the installers from a CI run (each run on `main` keeps them as the run's artifacts for a week), or
[build them](#build). Once you have a licence, the demo shop's customer portal offers the released installers too.

The Windows installers are not signed yet, so SmartScreen warns before the standalone app runs: choose **More info**,
then **Run anyway**. A macOS installer that isn't signed and notarised needs a right-click and **Open** the first time.

Open a plugin in your DAW, or run the standalone app. The licence strip at the top says where its licence stands.
Choose **Licence** to open the licence screen: activate with a serial, sign in with your account, start a trial, take
or borrow a seat, or work offline with a licence file.

### 2. Start Emberline's trial

On the licence screen, choose **Start trial**. The strip counts down the 14 days. There is one trial per computer:
starting again resumes it, and after it ends the strip offers the buy link.

### 3. Buy in test mode

**Buy** opens the demo shop's checkout. Nothing is charged: the payment page is the provider's test page, and which
provider it is depends on the one the demo seller has connected:

- **BillKit** (Mollie): Mollie's test payment page asks which outcome you want. Choose **Paid**. (Choose **Failed**
  to see the order cancelled instead.)
- **Stripe:** pay with Stripe's test card `4242 4242 4242 4242`, any future date, any CVC.
- **PayPal:** sign in with a PayPal sandbox buyer account, made in PayPal's developer dashboard. Your real PayPal
  login doesn't work there.

Then get the serial from the demo shop's customer portal: sign in with the email you bought with, and the portal
emails you a link or a code. Or skip the serial: choose **Sign in with your account** on the licence screen and approve
the plugin in the portal. In test mode the receipt email goes only to the seller's own team, never to a buyer
outside it, so don't wait for it.

If the checkout says "This shop doesn't take payments yet.", the demo seller hasn't connected a test payment provider
yet. The trial still works; buying waits until the seller connects one.

### 4. Borrow a Widefield seat

Activate Widefield on one computer: it takes one of three shared seats, which goes back when you close the plugin.
**Borrow for 7 days** keeps the seat so you can work offline. On a fourth computer, with three seats taken, the strip
says no seat is free.

### 5. Watch Longshadow's subscription

Buy Longshadow's monthly subscription as in step 3. When a subscription isn't renewed, the licence keeps working
for 3 days past the paid period, then the strip says it lapsed. **Renew** opens the customer portal. After renewing,
**Check now** on the licence screen turns it back on at once, and a renewal made while the plugin was closed works at
its next launch. A plugin that is already playing is never cut off mid-session.

### 6. Manage your licences

The demo shop's customer portal holds your licences, devices and downloads. **Renew** in the strip opens it; sign in
with the email you bought with, and the portal sends you a link or a code.

## Build them for your own account

To see Afterglow from the seller's side, build the plugins against your own account. Everything below stays in test
mode.

1. Sign up at [app.afterglow.audio](https://app.afterglow.audio) (**Create account**), and switch the mode at the top
   to **Test**.
2. In **Developers**, **API keys**, choose **Create key** twice:
   - one with **Kind** set to **Secret**. The dialog starts on **Restricted**: change it, because the setup script
     accepts only a secret key. It is shown once, so copy it.
   - one with **Kind** set to **Publishable**. This one goes inside the plugins.
3. Run the setup script. It needs `bash`, `curl` and `jq`:

   ```sh
   scripts/setup.sh test --out my-test.cmake
   ```

   It asks for the secret key (not echoed) and the publishable key, or reads them from `AFTERGLOW_SECRET_KEY` and
   `AFTERGLOW_PUBLISHABLE_KEY`. Never put the secret key on a command line. It refuses a key of the wrong mode, and a
   publishable key from another account.
4. Build with the config it wrote:

   ```sh
   cmake --preset dev -DAFTERGLOW_DEMOS_CONFIG=$PWD/my-test.cmake
   cmake --build --preset dev
   ```

5. Revoke the secret key in **Developers**, **API keys** (**Revoke**). The plugins never use it, and you can make
   another to run the script again.

The script creates, in your account's test mode, Emberline, Widefield and Longshadow with their policies and editions:
node-locked on two computers with a 14-day trial, three floating seats with 7 days' borrowing, and a monthly
subscription with rent-to-own after 12 payments. It finds what already exists, so running it again is safe. Then it
writes `my-test.cmake`: your account, the product IDs, the publishable key, your signing keys and the buy links. All of
it is public, as it is built into the plugins.

Now use the plugins as in [Try the plugins](#try-the-plugins), and watch your dashboard: **Licences** lists each trial
and licence (filter **Status** by **Trial**), and a licence's **Devices** tab shows its activations and borrowed seats.
To buy through your own buy links, first connect a payment provider in test mode in **Payments**: a BillKit test key,
Stripe in test mode or a PayPal sandbox app. One connection takes a mode's checkouts at a time, so turn one off to try
another. Until one is on, your checkout says "This shop doesn't take payments yet." Test receipts are emailed only to
your account's members: buy with your own email to see one.

## What each one shows, and which SDK calls do it

| What | Where | SDK |
|---|---|---|
| The seller's values: account, product, publishable key, signing keys | `common/Source/DemoConfig.cpp`, `common/Source/DemoInfo.cpp` | `pluginConfig()`, `parsePublicKey()` |
| Licensing starts from `prepareToPlay`, never a constructor | `common/Source/LicensedProcessor.cpp` | `PluginSession::prepare()` |
| Audio is gated after the effect, click-free, and never cut mid-playback | `common/Source/LicensedProcessor.cpp` | `LicenseGate::process()`, `PluginSession::audioEnabled()`, `PluginSession::transportPlaying()` |
| The licence screen: activation, trial, account sign-in, seats, offline files | `common/Source/DemoEditor.cpp` | `ActivationComponent` |
| The strip: where the licence stands, kept current | `common/Source/LicenceBar.cpp` | `LicenseController` (a `ChangeBroadcaster`), `View`, `headline()`, `checkNow()` |
| Each model's own words: trial, borrowed seat, lapsed subscription | `common/Source/LicenceHints.cpp` | `View::snapshot`, `View::claims`, `View::borrowHeldUntil`, `View::isSubscription()`, `View::paidThroughUnix()`, `View::ownedOutright()` |
| Whether the licence covers this build's release | `common/Source/LicenceHints.cpp` | `View::coversBuild()` |
| Each demo's look: an accent and a background, from which the whole theme is derived, and a token changed | `<plugin>/Source/<Plugin>Processor.cpp` | `Branding`, `Branding::adjustTheme` |
| The licence screen, knobs and strip in one look | `common/Source/DemoLook.cpp`, `common/Source/LicenceBar.cpp` | `SkinLookAndFeel`, `ActivationComponent::setBranding()` |
| The pictures above, drawn offscreen from the real editor | `shots/` | `Component::createComponentSnapshot()`, `previewScreens()` |

The effects themselves are apart from the licensing, in `<plugin>/Source/<Plugin>Dsp.cpp`. Every parameter ramps to
its new value, so automation never clicks. Emberline oversamples with linear-phase filters, delays its dry signal to
match, and reports the delay to the host, so the mix never comb-filters; a DC blocker after its curve takes out the
offset its warmth adds.

## Build

You need CMake 3.24 or later, a C++17 compiler (Xcode on macOS, Visual Studio 2022 on Windows, GCC on Linux) and git.
JUCE 9.0.6, clap-juce-extensions and the Afterglow JUCE SDK are fetched by CMake.

```sh
cmake --preset dev                  # Debug, test mode
cmake --build --preset dev
```

The plugins are in `build/dev/<plugin>/<Plugin>_artefacts/Debug/`. For the installers' build:

```sh
cmake --preset release -DAFTERGLOW_DEMOS_MODE=test   # or live
cmake --build --preset release
scripts/package.sh build/release
```

The installers go to `dist/test/` or `dist/live/`, after the mode the build was made in, and a test build's file names
say `test`. Add `-DAFTERGLOW_DEMOS_CONFIG=...` to either configure step to build for your own account.

On Linux, first install JUCE's dependencies and libcurl's development package. On Debian and Ubuntu:

```sh
sudo apt-get install libasound2-dev libjack-jackd2-dev libcurl4-openssl-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libxi-dev \
  libglu1-mesa-dev mesa-common-dev
```

On Windows, configure with the Visual Studio generator and build with `--config Debug` or `--config Release`. JUCE builds
no AU there.

### Test mode and live mode

`AFTERGLOW_DEMOS_MODE` picks the demo seller's config the plugins are built with: `config/test.cmake` (the default) or
`config/live.cmake`. A test build activates test licences and sells through test mode, where nothing is charged; a live
build is the real thing. Every value in these files is public: it is built into the plugins. If a config is still
empty, the build works and says so, and the plugins show `BAD_CONFIG`. `AFTERGLOW_DEMOS_CONFIG` overrides both with a
file of your own.

### Which SDK

`cmake/AfterglowSdk.cmake` pins the Afterglow JUCE SDK: a release archive and its SHA-256 from the release's
`SHA256SUMS`, or a commit of its repository (`-DAFTERGLOW_SDK_GIT_COMMIT=<hash>`). To build against a checkout on disk,
pass `-DFETCHCONTENT_SOURCE_DIR_AFTERGLOW=/path/to/afterglow-juce`.

### Signing

`scripts/package.sh` signs when every variable of a platform's signing is set, and says so when none is. Some set and
some not stops it, so nothing ships half signed:

| Platform | Variables |
|---|---|
| macOS | All three: `AFTERGLOW_APPLE_APP_IDENTITY` (Developer ID Application, signs the bundles with the hardened runtime, and the standalone app with `scripts/Standalone.entitlements` so it may use the audio input), `AFTERGLOW_APPLE_INSTALLER_IDENTITY` (Developer ID Installer, signs the `.pkg`), `AFTERGLOW_APPLE_NOTARY_PROFILE` (a `xcrun notarytool store-credentials` profile: notarises and staples the `.pkg`). |
| Windows | One of two: Azure Artifact Signing, `AFTERGLOW_WINDOWS_SIGNING_ENDPOINT`, `AFTERGLOW_WINDOWS_SIGNING_ACCOUNT`, `AFTERGLOW_WINDOWS_SIGNING_PROFILE`, `AFTERGLOW_WINDOWS_SIGNING_DLIB`, with `AZURE_TENANT_ID`, `AZURE_CLIENT_ID` and `AZURE_CLIENT_SECRET` or `az login`. Or a certificate in the store: `AFTERGLOW_WINDOWS_SIGNING_THUMBPRINT` and `AFTERGLOW_WINDOWS_TIMESTAMP_URL`. |

Every signature is timestamped.

### AAX

There is no AAX build. Adding one takes Avid's AAX SDK, which is under Avid's own licence and is never part of this
repository: point JUCE at it with `juce_set_aax_sdk_path()` before the plugins are added, add `AAX` to `FORMATS` in
`cmake/DemoPlugin.cmake`, and sign the bundle with PACE's tools for Pro Tools to load it. The licence works the same in
AAX as in the other formats.

## Releases

`scripts/release.sh test|live` publishes `dist/test/` or `dist/live/` as each plugin's release on Afterglow with the
[afterglow CLI](https://github.com/miraclesupernova/afterglow-cli), so customers download them from the customer portal
and running plugins are offered the update. It needs a secret key of that mode, or a restricted key with
`releases:read` and `releases:write`, in `AFTERGLOW_API_KEY`. It publishes only what `scripts/package.sh` packaged from a build of that
mode, so a test build never goes out as live.

## Built with JUCE: licences

The source here is under the MIT licence (see [LICENSE](LICENSE)), copyright Miracle Supernova OÜ.

The plugins are built with [JUCE](https://juce.com), which has its own licence. A binary built from this source
includes JUCE, so distributing one is governed by JUCE's licence too: the AGPLv3, or a commercial JUCE licence. The MIT
licence of this source is compatible with both.

**Our installers are AGPLv3.** The Emberline, Widefield and Longshadow installers Miracle Supernova OÜ distributes (from
the customer portal and from this repository's CI) use JUCE under its open-source licence, so their binaries are
distributed under the [GNU AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html). Their corresponding source is this
repository at the release's tag (`v1.0.0` for version 1.0.0). Each installer says so in its `NOTICE.txt`, which the
macOS installer shows as its licence page. The source itself stays MIT. The Afterglow JUCE SDK is MIT. CLAP support comes from
[clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions), under its own licence.

## Contributing

This repository is published from Afterglow's own source, and each publish replaces its contents, so it doesn't
take pull requests. Report a bug or ask for a change in an
[issue](https://github.com/miraclesupernova/afterglow-demos/issues), or at <support@afterglow.audio>.
[AGENTS.md](AGENTS.md) is the short guide for a coding agent, or a person, building these demos.

## Support

Please report bugs and ask questions at <support@afterglow.audio>.
