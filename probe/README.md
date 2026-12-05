# probe

A command-line check of the demos' licensing, with no host and no audio. It runs the plugins' seller config
(`../common/Source/DemoInfo.cpp`, with the product asked about) and the SDK's `LicenseController` against the config's API, on this computer's real
licence folder, and prints the state, the SDK's headline and the demo's hint.

```sh
cmake --preset dev -DAFTERGLOW_DEMOS_BUILD_PROBE=ON
cmake --build --preset dev --target afterglow_demos_probe
build/dev/probe/afterglow_demos_probe_artefacts/Debug/afterglow_demos_probe emberline trial
```

Commands: `status` (the default, from the licence file), `check` (asks the server now), `trial`, `activate SERIAL`, `borrow`, `remove`. It exits 0 when a new plugin instance
would play, 1 when it wouldn't, 2 on a usage error. Whatever it activates, the installed plugins see too.
