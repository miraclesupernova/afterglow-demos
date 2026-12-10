# shots

Draws each demo's editor to PNG files, in the demo's own look: the knobs under the licence strip, and the licence
screen. The pictures in each plugin's `docs/` come from it. It is also a small worked example of theming: each
plugin's look is a `Branding` in its `<Plugin>Processor.cpp`, which `DemoLook` and the SDK's licence screens both
draw with, and this draws the real editor in it.

Each plugin gets `<Plugin>_Shots` with `-DAFTERGLOW_DEMOS_BUILD_SHOTS=ON` (off by default, so the plugins' builds
don't change): a console app built from the plugin's own sources and config. It makes the plugin's processor, starts
it as a host does (`prepareToPlay`), runs one command on the plugin's real `LicenseController`, against the config's
API and on this computer's real licence folder (as the probe does), then draws the editor offscreen with
`Component::createComponentSnapshot` at scale 2. No window opens.

```sh
cmake --preset dev -B build/shots -DAFTERGLOW_DEMOS_BUILD_SHOTS=ON -DAFTERGLOW_DEMOS_BUILD_TESTS=OFF \
  -DAFTERGLOW_DEMOS_CONFIG=$PWD/my-test.cmake
cmake --build build/shots --target Emberline_Shots Widefield_Shots Longshadow_Shots
build/shots/emberline/Emberline_Shots_artefacts/Debug/Emberline_Shots emberline/docs trial --remove
build/shots/widefield/Widefield_Shots_artefacts/Debug/Widefield_Shots widefield/docs activate SERIAL --remove
```

`<Plugin>_Shots FOLDER [trial | activate SERIAL] [--remove]` writes `FOLDER/<plugin>.png` (the knobs) and
`FOLDER/<plugin>-licence.png` (the licence screen). `trial` starts the plugin's trial, `activate` activates a serial
(a Widefield licence or a Longshadow subscription made in your test account), and with neither it draws the licence
as it stands. `--remove` takes the licence off this computer afterwards, so the seat is free again; a floating seat
goes back as the app closes in any case. It exits 0 when both files were written, 1 when one wasn't, 2 on a usage
error.

There is no automated test: the pictures are checked by eye. The SDK's `previewScreens()` draws every state of the
licence screen in a branding, with no server, for the states this can't reach.
