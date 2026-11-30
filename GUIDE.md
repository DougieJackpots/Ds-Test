# Moonline: beginner's code and modding guide

This project is a C program for the Nintendo DS. It is not built like a website: the C files are compiled into an ARM9 program, then packaged with an ARM7 helper and the DS icon/banner to make `Moonline.nds`.

## 1. How the game works

Think of the project as four parts that talk to one another:

| File | Its job | When you will edit it |
|---|---|---|
| `source/game.c` | The rules and the content: fish, places, prices, catch odds, reel tension, travel, day/night | Add fish, stages, gear, or change balance |
| `source/game.h` | Shared names, limits, structs, and game states | Add a new location enum or a new saved field |
| `source/main.c` | Reads buttons/touch, changes menus, calls game rules, draws the lower screen, and saves progress | Fix controls, menus, UI, autosave triggers |
| `source/scene.c` | Draws the top-screen 3D scenery and fish models | Make a place look different |
| `source/save.c` | Reads and writes the two save files | Fix save compatibility or durability |
| `source/music.c` | Starts Maxmod and chooses a location-specific music module | Change music selection or playback |

### The fishing state machine

`game.h` defines the modes: `READY`, `CASTING`, `WAITING`, `BITE`, `FIGHT`, `RESULT`, plus the `TRAVEL`, `MARKET`, and `JOURNAL` menus. `game_step()` in `game.c` moves between the fishing modes. The main loop reads the controls in `main.c`, passes the relevant press/hold values into `game_step()`, and `scene_draw()`/`draw_ui()` display the result.

The game clock is separate from the frame counter. The timer in `main.c` runs at `CLOCK_HZ` (10 ticks per second), and `game_clock()` advances the 10-minute day. The fishing animation/state machine updates once per video frame.

### How fish are selected

Fish are stored in one flat array. The eight entries for location 0 are first, the eight for location 1 are next, and so on. `choose_fish()` looks only at the current location's eight fish. `rarity` selects a base probability weight; better bait and casting into a hotspot increase the weight of rarer fish.

`collection` is a 64-bit set of flags. Bit 0 means the first fish was discovered, bit 1 means the second, and so on. `discovered` is the count shown in the UI and is rebuilt from those bits when a save is loaded.

## 2. Add another unique location

The current version has eight locations and exactly eight fish per location. To add another, work through these steps together:

1. **Add the enum value in `source/game.h`.** Put it before `LOCATION_COUNT`. The collection currently uses `uint64_t`, so keep `LOCATION_COUNT * FISH_PER_LOCATION` at **64 or fewer** unless you redesign the collection representation and save format.
2. **Add its `Location` row in `source/game.c`.** The fields are name, subtitle, travel fee, sky RGB, water RGB, bank RGB, and accent RGB. DS RGB channels are 0–31, not 0–255.
3. **Add three hotspot X positions.** Each value in `hotspots` is in hundredths of a world unit. The dark patches drawn in `scene.c` and the cast hit-test both use this same array.
4. **Add eight fish rows at the end of `fish[]`.** Keep each block in the same order as the locations. Fields are name, coin value, rarity (0–4), strength, shape (0–3), and RGB (0–31). Fish values use a 16-bit number; `rarity`, `strength`, and `shape` are small 8-bit values.
5. **Draw the location in `source/scene.c`.** `banks()` controls the distant bank shapes. Add a special `g->location == YOUR_STAGE` branch for distinctive geometry, and add foreground details in `scene_draw()` if needed. Use `color()`, `tint()`, `flat()`, `beam()`, `peak()`, and `round_shape()`—these are the small drawing helpers already used by the game.
6. **Add a track if you have one.** Use the lowercase filename from the music section below. The music selector will fall back to `moonline.xm` when a stage track is missing.

The current two extra examples are `MARSH` and `CALDERA`. Compare their data rows in `game.c` and drawing branches in `scene.c` before creating your own.

## 3. Add fish or tune difficulty

In `source/game.c`, the `fish[]` table is the content list. The `strength` affects the length and tension of the fight. `value` controls the sale price. `rarity` controls how often the species is selected; 0 is common and 4 is legendary. `shape` selects the fish model proportions in `fish_model()` in `scene.c`.

The fishing balance is mainly in `choose_fish()` and `game_step()`:

- `base[]` is the starting weight for each rarity.
- `bait` and `hotspot` adjust rare-fish weights.
- `bite_at` controls how long you wait for a bite.
- `progress` rises while reeling; `tension` rises while holding and falls when released.
- `strength` is read from the hooked fish to make tougher fish harder to land.

Change one group of values at a time, then test a whole fishing day. Avoid making all rare fish too easy to catch just by increasing every weight.

## 4. Add your own music

The Nintendo DS does not natively play MP3 or OGG in this game's Maxmod setup. BlocksDS Maxmod handles tracker modules (XM, MOD, S3M, IT) and can also package WAV sound effects.

- Main background track: `assets/music/moonline.xm` (or `.mod`, `.s3m`, `.it`). This file is required to activate the Maxmod build path.
- Optional location tracks: `pond.xm`, `river.xm`, `beach.xm`, `reef.xm`, `ice.xm`, `moon.xm`, `marsh.xm`, `caldera.xm`.
- Music can be composed or edited in OpenMPT. Export to a supported module format, keep the sample count and sample sizes reasonable, and test it in the target emulator/hardware.
- The Makefile runs `mmutil` to create `build/soundbank.bin` and `source/soundbank.h`. It adds `-lmm9` and the `arm7_maxmod.elf` helper when `moonline.*` exists. Otherwise `music.c` compiles as a no-op and the game still builds without music.

When adding a location beyond the current eight, update `module_for_location()` in `source/music.c` with a new `#ifdef MOD_YOUR_FILENAME` case and add the matching file in `assets/music/`.

## 5. How saving works, and how to diagnose it

`save.c` writes two files on the FAT volume:

- `fat:/moonline-a.sav`
- `fat:/moonline-b.sav`

Every write alternates to the other slot, increments a generation counter, and includes a checksum. After writing, it reopens the slot and verifies the contents. On startup, the game picks the newest valid slot. This helps recover from an interrupted or corrupted write.

The current version also stores the day clock and the unsold basket, so resuming does not silently throw away fish you have caught but not sold. The reader still accepts the original `MOO1` save structure and upgrades it in memory; the next successful write uses the newer structure.

If the screen reports **No save storage detected**, `fatInitDefault()` could not initialise the DLDI/FAT device. Use a flashcart with working DLDI support, or enable writable SD/FAT storage in your emulator. If it reports **Save failed**, check that the card is writable and has free space. Keep both save files together; they are redundant recovery slots.

The save system cannot recover data that was never checkpointed, and it cannot write if the emulator/flashcart does not expose writable FAT storage. If you add a new persistent field to `Game`, add it to the current `Checkpoint`, its load code, validation, and migration logic before relying on it.

## 6. Build and test workflow

Install BlocksDS and the Wonderful Toolchain, then run `make` from the project directory. The Makefile expects the common Linux installation paths `/opt/blocksds/core` and `/opt/wonderful`; override them if your installation differs.

A good change/test cycle is:

1. Make one small change.
2. Run `make clean && make` so generated objects and optional soundbank files are rebuilt.
3. Start `Moonline.nds` in an emulator. Test the title, cast/hook/reel, travel, journal pages, market, and a full day.
4. For save changes, catch a fish, sell or keep it, close/restart the ROM, and check that the day, coins, location, fish log, gear, and basket are what you expect.
5. For audio, listen for looping and location track changes. Test on a real DS where possible because emulator audio can differ.

The build environment used to inspect this archive did not include the BlocksDS/Wonderful Toolchain, so the edited C source and Makefile have not been compiled into a verified `.nds` here. The project changes are in place, but run the build/test steps above on a machine with BlocksDS installed before using the ROM.
