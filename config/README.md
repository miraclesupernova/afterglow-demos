# config

The seller each build is made for, one file per mode: `test.cmake` and `live.cmake`. The build picks one with
`-DAFTERGLOW_DEMOS_MODE=test` (the default) or `live`, or reads another file given with `-DAFTERGLOW_DEMOS_CONFIG=path`.

Every value is public and is built into the plugins: the account ID, each product's ID, a publishable key, the account's
signing public keys, the API's address, the buy links and the customer portal. `../scripts/setup.sh` writes them. While a
file is still empty the build works, and the plugins say `BAD_CONFIG`.
