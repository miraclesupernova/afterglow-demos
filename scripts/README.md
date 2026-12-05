# scripts

| Script | What |
|---|---|
| `setup.sh` | The seller's side: creates (or finds) the three products, their policies, the trial and the editions in an account, and writes `../config/<mode>.cmake`. Takes the account's secret key without echo. |
| `setup_test.sh` | Tests that `setup.sh` refuses a key or an account of the other mode before it changes anything, and a publishable key of no account or another before it writes the config. |
| `package.sh` | The installers in `../dist/<mode>`: a `.pkg` on macOS (`package-macos.sh`, signed and notarised when the Apple variables are set; the standalone app with `Standalone.entitlements`), a zip on Windows (`package-windows.sh`, signed when the Windows variables are set), a tarball on Linux. |
| `release.sh` | Publishes `../dist/<mode>` as each plugin's release with the `afterglow` CLI, if its stamp names that mode. |
| `dist.sh` | What both agree on: the installers' names and the mode stamp. |
| `dist_test.sh` | Tests the mode stamp and names, the signing variables (all or none), and the standalone app's entitlement. |

Each script's header lists its arguments and the variables it reads. Run `scripts/setup_test.sh` after changing
`setup.sh`, and `scripts/dist_test.sh` after changing the packaging or the release.
