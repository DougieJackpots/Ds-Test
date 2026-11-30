# Moonline camera and scene repair

This repair targets the regressions reported after the expanded DS update.

## What changed

- Restored the original camera bounds: 26 degrees left/right and 8 degrees up/down.
  The expanded 40/11 range let the player look beyond the original water and
  background framing, exposing scene edges and misplaced background objects.
- Restored the stronger `aim_shift` coefficient (`0.0044`) so the fishing rod
  tracks the player's foreground view more closely while looking left/right.
- Kept the original water, shoreline, and cloud geometry intact instead of
  redesigning the scene; the correction is focused on the camera regression.
- Kept the corrected Up/Down input direction, scattered lily pads, expanded
  fish collection, new stages, rods, journal, music support, and save system.

## Files to inspect

- `source/game.h`: `AIM_LIMIT` and `TILT_LIMIT`.
- `source/scene.c`: rod `aim_shift` and the rod `handle`, `joint`, and `tip` points.
- `source/main.c`: the existing vertical input inversion correction.

## Rebuild

From this project folder, run:

```sh
make clean
make
```

Then test in an emulator or on the DS. Check the default view, the full allowed
left/right pan, the maximum up/down tilt, the water horizon, and whether the rod
stays visually aligned with the player's foreground position.

A successful host syntax check cannot prove how the 3D scene looks on the DS.
