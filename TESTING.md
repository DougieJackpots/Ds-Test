# Source checks performed for this update

The BlocksDS/Wonderful ARM cross-toolchain is not installed in the editing
container, so a final Nintendo DS `.nds` ROM has not been compiled here.

The following checks were performed with host GCC and small libnds/FAT stubs:

- All five C source files passed `-std=c11 -Wall -Wextra -Wpedantic` syntax checks.
- All five C source files compiled to host object files with `-O2 -Wall -Wextra`.
- The optional `HAVE_MUSIC` branch in `music.c` passed a syntax check with a
  stub Maxmod soundbank header.
- Gameplay test confirmed 10 locations, 80 non-empty fish entries, travel
  unlocks, all seven rod levels, all five bait levels, and fish-size maths.
- Bluegill returns exactly 5, 9, and 16 coins for small, average, and big sizes.
- Save test confirmed an MOO3 round-trip including a species in the second
  collection word, its catch count, best size, basket, coins, and gear.
- Save test confirmed MOO2 and MOO1 files migrate and retain their discovered
  fish, day, coins, location, and other fields supported by the old format.
- The Makefile dry-run resolved the expected compile/link/package commands.

Still required on a machine with BlocksDS and Wonderful Toolchain:

1. Run `make clean && make`.
2. Test camera movement and the dock visually in an emulator or on a DS.
3. Test each new fish model and stage visually; host syntax tests cannot replace
   a real 3D rendering check.
4. Test the two save files on the target emulator/flashcart DLDI filesystem.
5. Test optional music with actual tracker module files.


## Camera regression repair checks

- Restored `AIM_LIMIT` to 26 and `TILT_LIMIT` to 8, matching the original DS
  camera framing. The expanded 40/11 limits let the player look beyond the
  designed water and background composition.
- Restored the rod's yaw compensation from `0.0022` to `0.0044` so it tracks
  the player's foreground view more closely while looking left/right.
- The original water, bank, and cloud geometry is otherwise left intact; this
  avoids redesigning the scene while correcting the camera regression.
- Host GCC syntax checks passed for `game.c` and `scene.c` with a lightweight
  libnds graphics stub. Source assertions checked the camera bounds, rod
  compensation, and corrected Up/Down input.

These checks do not replace an in-emulator or on-hardware visual test. The
BlocksDS/Wonderful ARM toolchain is not installed here, so no new `.nds` ROM
has been built in this environment.

## Daily pools, night log, and bobber follow-up

- `game.c` compiled with host GCC using `-std=c11 -Wall -Wextra -Wpedantic -Werror`.
- Daily pool layout tests passed for all 10 locations over 12 in-game days. The
  test checked that each pool changes on the next day, remains inside the
  casting range, and that the visual/casting hotspot helper agrees on centres.
- `main.c`, `scene.c`, `save.c`, and `music.c` passed host GCC syntax checks
  with lightweight libnds/FAT stubs and warnings treated as errors.
- Source checks confirmed the day menu no longer exposes the Fish Log, the
  Night Market opens it, and a caught row selects the `FISH_VIEWER` mode.
- The specimen scene uses the recorded best catch size, full fish colours, and
  an animated tail/body offset; viewer input returns to the journal without
  applying camera or fishing controls.
- Bobber geometry was repositioned around the water plane and its bite motion
  now dips down. This was code-reviewed but still needs visual confirmation on
  an emulator or DS.

The updated project has not been built into a new `.nds` ROM here because the
BlocksDS and Wonderful Toolchain executables are unavailable in this container.
