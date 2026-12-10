# cmake

| File | What |
|---|---|
| `AfterglowSdk.cmake` | Where the Afterglow JUCE SDK comes from: a release archive pinned by its SHA-256, a commit of its repository, or a checkout on disk (`FETCHCONTENT_SOURCE_DIR_AFTERGLOW`). The one place its version is pinned. |
| `DemoConfig.cmake` | Reads the mode's config (`../config`), checks it, and warns when it is still empty. |
| `DemoPlugin.cmake` | `afterglow_demo_plugin()`: one demo as VST3, AU, CLAP and Standalone, wired to its product, and with `AFTERGLOW_DEMOS_BUILD_SHOTS` its `<Plugin>_Shots` (`../shots`). Also a note on adding AAX. |
