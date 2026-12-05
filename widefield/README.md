# Widefield

A stereo widener. Mid/side width runs from mono to twice as wide, and the side's low end is removed below a crossover so the bass stays mono; then an output trim.

**How it's sold:** Floating seats: three computers at once. A seat is lent while the plugin is open and goes back when it closes, and can be borrowed for up to 7 days offline.

The licensing is `../common`'s; this folder holds the effect (`WidefieldDsp`) and its parameters (`WidefieldProcessor`).
`MidSide.h` is the mid/side arithmetic. Both are tested in `../common/tests`.

Build it with the others (see the README at the top), or alone:

```sh
cmake --build --preset dev --target Widefield_All Widefield_CLAP
```
