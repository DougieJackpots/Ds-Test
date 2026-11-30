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
