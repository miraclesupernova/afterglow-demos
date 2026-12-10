# Working in the Afterglow demo plugins

For anyone, person or coding agent, who builds these demos for their own Afterglow account or reads
them as the worked example of the [Afterglow JUCE SDK](https://github.com/miraclesupernova/afterglow-juce).
The README has the full walk-through.

## Build them for your own account

Stay in test mode until everything works: test keys, test licences, test checkouts. Nothing is
charged there.

1. In the console's **Test** mode, make a secret key and a publishable key (**Developers**,
   **API keys**).
2. Write a config for your account (it needs `bash`, `curl` and `jq`):

   ```sh
   scripts/setup.sh test --out my-test.cmake
   ```

   The script asks for the secret key without echoing it, or reads `AFTERGLOW_SECRET_KEY` from the
   environment. Let it ask, or set the variable from a secret store. Never type the secret key into a
   command, never write it into a file here, and never commit it. The script uses it only to set up
   your account; the plugins never see it.
3. Build with that config:

   ```sh
   cmake --preset dev -DAFTERGLOW_DEMOS_CONFIG=$PWD/my-test.cmake
   cmake --build --preset dev
   ```

4. Revoke the secret key in the console when you are done. You can make another to run the script
   again; it finds what it already made.

Every value in a config file (`my-test.cmake`, `config/test.cmake`, `config/live.cmake`) is public:
the account ID, product IDs, publishable key, signing keys and buy links are built into the plugins.
A secret (`agsk_`) or restricted (`agrk_`) key never belongs in one.

## Where to look

- `common/Source/` holds the licensing code all three plugins share. It is the worked example of the
  SDK: `pluginConfig()` in `DemoConfig.cpp`, licensing started from `prepareToPlay` and audio gated
  after the effect in `LicensedProcessor.cpp`, the licence screen in `DemoEditor.cpp`, the licence
  strip in `LicenceBar.cpp`. Copy its patterns, not its values.
- `<plugin>/Source/` holds each effect's DSP, apart from the licensing, and its look: a `Branding`
  in `<Plugin>Processor.cpp` that the knobs, the strip and the licence screen all draw in.
- `shots/` draws each plugin's editor offscreen to the pictures in `<plugin>/docs/`
  (`-DAFTERGLOW_DEMOS_BUILD_SHOTS=ON`); redraw them after changing a look.
- `cmake/AfterglowSdk.cmake` pins the SDK: a release archive by its SHA-256, or a commit.
- `scripts/` holds the setup, packaging and release scripts; each script's header lists its
  arguments and the variables it reads.

## Checks

- Tests: the presets build them (`AFTERGLOW_DEMOS_BUILD_TESTS` is on by default); run
  `ctest --test-dir build/dev` after a `dev` build (on Windows add `-C Debug`).
- After changing a script, run `scripts/setup_test.sh` and `scripts/dist_test.sh`.
- Format C++ with the `.clang-format` at the root: `clang-format -i` on every file you change.

## Changes: issues, not pull requests

This repository is published from Afterglow's own source, and each publish replaces its contents,
so a pull request here can't be merged. Report a bug or ask for a change in an
[issue](https://github.com/miraclesupernova/afterglow-demos/issues), or write to
<support@afterglow.audio>.
