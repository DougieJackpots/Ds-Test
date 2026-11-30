# Moonline: commented beginner's code and modding guide

This guide goes with the source code. I added comments to the C files, headers,
and Makefile to explain the purpose of the main pieces. The comments describe
what a function or block does; this guide explains where to make the most useful
changes yourself.

Moonline is a Nintendo DS homebrew game written in C. BlocksDS compiles the C
files for the DS's ARM9 processor, then packages the executable and ARM7 helper
into `Moonline.nds`.

## 1. Where everything lives

| File | What it controls | Good place to start when you want to… |
|---|---|---|
| `source/game.h` | Shared limits, structures, enums, and game states | Add a field or a new location ID |
| `source/game.c` | Fish list, locations, prices, fish selection, fishing rules, upgrades | Add fish, tune rarity, change prices or rod stats |
| `source/scene.c` | 3D geometry, fish bodies/patterns, shadows, dock, scenery | Change what the game looks like |
| `source/main.c` | Controls, touchscreen menus, lower-screen UI, game loop, save triggers | Change buttons, menus, log layout or interface styling |
| `source/save.c` | FAT files, checksums, recovery slots, save migrations | Change what progress is remembered |
| `source/music.c` / `source/music.h` | Optional Maxmod music selection | Add a soundtrack for a new location |
| `source/font.h` | Pixel font bitmaps | Change individual letter shapes |
| `Makefile` | Compiler flags, audio packaging, ROM assembly | Build the `.nds` file |
| `assets/music/` | Your own music modules | Add background music |

The comments in each source file are intended to be read alongside the code.
For example, a function comment tells you the purpose of a function, and the
comments inside it explain the less obvious calculations.

## 2. How a fishing cast works

`game.h` defines the modes of the fishing minigame:

1. `READY`: player aims and starts a cast.
2. `CASTING`: the line and bobber move out into the water.
3. `WAITING`: a fish approaches below the waterline; the player watches for a bite.
4. `BITE`: the bobber signals that a fish has taken the bait.
5. `FIGHT`: the player holds to reel and releases to reduce line tension.
6. `RESULT`: the fish is landed or escapes.

`main.c` reads the D-pad, buttons, and touchscreen. It calls `game_step()` in
`game.c`, then `scene_draw()` and `draw_ui()` display the new state. `game.c`
contains the rules; `scene.c` contains the visuals. Keeping those jobs separate
makes it easier to change a fish's strength without also changing its model.

The in-game day clock is separate from the per-frame fishing animation. The DS
timer calls `clock_tick()` at `CLOCK_HZ` ticks per second. `game_clock()` uses
those ticks to advance the 10-minute day.

## 3. Fish designs: stripes, spots, bands and patches

Fish data is in the `fish[]` table in `source/game.c`. There are eight entries
per location, in the same order as the location list. A fish row contains:

```c
{"Bluegill", 9, 0, 1, 0, 7, 21, 29}
```

The values mean:

- `Bluegill`: name shown after the catch and in the Fish Log.
- `9`: price of an average-sized fish.
- `0`: rarity (0 common, 4 legendary).
- `1`: fight strength.
- `0`: body shape (0–3).
- `7, 21, 29`: body colour (red, green, blue), each from 0 to 31.

`fish_markings()` in `source/scene.c` draws one of six repeatable surface designs:

- stripes;
- spots;
- two broad bands;
- irregular patches;
- a contrasting tail/dorsal fin;
- tiny scales/speckles.

The pattern number is derived from the fish's index, so it does not need a
texture file. The `accents` table inside `fish_markings()` chooses the secondary
colour. To give a fish a different design, change the `pattern` calculation or
the accent palette. To add another design, add a new `case` in the `switch`
and draw it using `beam()`, `tri()`, or `round_shape()`.

`fish_model()` receives `silhouette=true` for a fish under the water. It uses a
dark blue palette and skips the bright markings and eye. When the fish is
caught, `RESULT` calls the same function with `silhouette=false`, revealing the
full body colour and markings.

## 4. Fish shadows before the catch

The underwater shadow is drawn in `scene_draw()` when the game is in `WAITING`,
`BITE`, or `FIGHT`. It is placed below the water plane and moves gradually using
the game tick. The bobber and line are rendered afterwards, so the shadow
appears to be swimming beneath them.

You can tune the feel in this block:

```c
float shadow_y = g->mode == BITE ? -.29f : -.36f;
float shadow_size = .40f + fish[g->target].strength * .026f;
```

- A more negative `shadow_y` moves the fish deeper.
- A larger `shadow_size` makes the underwater shape easier to see.
- The `swim` and `depth_wave` calculations change how it drifts.

The colourful model is deliberately saved for the catch result screen.

## 5. Add a location and its fish

There are now ten locations and 80 fish. To add another location, work through
all of these steps together:

1. Add a new enum entry before `LOCATION_COUNT` in `source/game.h`.
2. Add a `Location` row in `source/game.c` with its name, subtitle, travel fee,
   sky, water, bank, and accent colours. RGB channels are 0–31.
3. Add three hotspot positions in `hotspots[]`, using hundredths of a world unit.
4. Add exactly eight fish rows at the end of `fish[]` for the new destination.
5. Add a background/shore branch in `banks()` in `scene.c` and any extra scenery
   in `scene_draw()`. `peak()`, `stalactite()`, `beam()`, `flat()`, and
   `round_shape()` are the basic low-poly drawing tools.
6. Add an optional `case NEW_LOCATION` in `music.c`, then put a matching track
   such as `new_location.xm` into `assets/music/`.

The current two new locations are:

- **Glimmerdeep Cavern**: a dark underground pool with crystal pillars, overhead
  stalactites, glowing cavefish and a blue/teal palette.
- **Cinderheart Grotto**: an enclosed volcanic cave with basalt walls, thermal
  vents, steam, orange light and heat-adapted fish.

Emberfall Caldera remains the open volcanic lake. Cinderheart Grotto is a
separate cave environment rather than another copy of the same stage.

### Collection limit

`Game.collection[]` is a two-word (128-bit) set. `FISH_COUNT` must not exceed
128 unless you expand the collection and the save format again. The current
ten locations contain 80 fish. If you change `FISH_PER_LOCATION`, update the
fish table, save validation, travel menu, and journal together.

## 6. Fish sizes and selling prices

Every encounter gets one of three size classes:

- 28% chance of **small**;
- 58% chance of **average**;
- 14% chance of **big**.

The average coin value lives in the fish table. `game_fish_sale_price()` applies
a size multiplier:

- small: 55% of the average value;
- average: 100%;
- big: 180%.

For Bluegill, the average value is 9 coins, so rounding gives **5 coins for a
small fish, 9 for an average fish, and 16 for a big fish**. The same formula is
used for every species. `game_fish_average_cm()` sets an average length from the
fish's strength and body shape; `game_fish_length_cm()` scales it for the size
class. You can adjust the formula if you want a more realistic length range for
individual species.

The Fish Log now shows:

- whether a species has been discovered;
- how many of that species you have caught;
- your largest recorded specimen in centimetres.

The size-based sale price is added to the basket at the moment a fish is landed,
so the Night Market sells the correct amount even if the player closes the game
later.

## 7. Rods, bait and the economy

Rod and bait levels are controlled separately:

- `MAX_ROD` is the highest rod level; `rod_prices[]` and `rods[]` must contain
  six upgrade prices and seven rod names.
- `MAX_BAIT` is the highest bait level; `bait_prices[]` and `baits[]` must
  contain four upgrade prices and five bait names.

To add another rod, increase `MAX_ROD`, append a price to `rod_prices[]`,
append a name to `rods[]`, and append grip/shaft colours to the two rod palettes
in `scene_draw()`. `game_buy()` uses the correct maximum automatically. Each
level now has its own visible rod colours. The rod level improves reel progress
and reduces tension growth in `game_step()`; the tension calculation uses signed
math so a high rod cannot overflow when fighting a weak fish.

Location unlock prices, rod prices, bait prices, and fish average values were
rebalanced together. Change only a few amounts at a time and play several
in-game days; otherwise one profitable fish can make all later upgrades trivial.

## 8. Make the UI more personal

The lower screen is drawn in `source/main.c` into a 256 by 192 pixel buffer.
The wood grain is generated once by `prepare_grain()`. `rect()` paints a flat
rectangle, `label()` draws small text, `title_label()` draws larger headings,
`mark()` draws tiny icons, `frame()` creates the dark/brass panel border, and
`button()` draws the timber controls.

The Fish Log has a parchment-like panel and ruled rows in `journal_ui()`. To
change its style, adjust `PAPER`, `PAPER_INK`, `PAPER_RULE`, and `LEAF` near the
top of `main.c`. You can also change the row spacing, border colours, icon
position, or header text in `journal_ui()`. Use the `RGB(r,g,b)` macro with
0–31 channel values.

For a larger redesign, keep input handling in `update()` separate from drawing.
Changing a button's drawing position does not automatically change its touch
hitbox: update the matching `t.px` / `t.py` check in `update()` too.

## 9. Camera, dock, and look controls

D-pad and touch input are converted to `g->aim` and `g->tilt` in `main.c`.
`AIM_LIMIT` and `TILT_LIMIT` are in `game.h`. The 3D camera reads those values
in `scene_draw()` using `glRotateY()` and `glRotateX()`.

The dock is drawn near the end of `scene_draw()`. Its deck is made of repeated
`flat()` planks; four long posts extend below the water so it does not look like
a floating platform. The rod's `handle`, `joint`, and `tip` points are placed so
the handle remains over the wider deck as the player looks around. If you move
the dock, move the rod points and the support posts together.

The vertical input is already corrected: Up looks up and Down looks down.
Horizontal look is still left/right. Increase `AIM_LIMIT` slowly; very large
values can make the camera reveal the edge of the low-poly scene.

## 10. Saving and older save files

The game writes two files on the FAT volume:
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

Each write alternates between the two slots, increases its generation number,
adds a checksum, flushes the file, and reads it back for verification. On
startup, the newest valid slot is chosen. If one file is damaged, the other
slot can still be loaded.

The current `MOO3` format stores:

- day, coins, gear, destination and unlocked destinations;
- time remaining and the unsold catch basket;
- 128 collection bits (80 currently used);
- per-species catch counts and biggest recorded lengths.

The loader also recognises the previous `MOO2` and original `MOO1` formats.
Older discoveries are carried over; because old files did not store catch
counts or sizes, each old discovered species is migrated as one catch with an
average-size record.

If the screen says **No save storage detected**, `fatInitDefault()` could not
initialise writable DLDI/FAT storage. Use a flashcart with a working DLDI driver
or enable writable SD/FAT storage in your emulator. **Save failed** means the
file could not be written or verified: check write protection, free space, and
that both save files are on the expected FAT device.

If you add another persistent field to `Game`, add it to `Checkpoint`, copy it
in `save_checkpoint()`, restore it in `save_open()`, and consider what value an
older save should receive in `convert_v1()` and `convert_v2()`.

## 11. Add your own music

The DS Maxmod setup supports tracker modules in **XM, MOD, S3M, and IT** formats.
It does not directly play MP3 or OGG. Use a tracker such as OpenMPT to create
music or export a compatible module. Only use music you created or have
permission to include.

- Main theme: `assets/music/moonline.xm` (or `.mod`, `.s3m`, `.it`).
- Location themes: `pond`, `river`, `beach`, `reef`, `ice`, `moon`, `marsh`,
  `caldera`, `cavern`, and `cinder_grotto` with a supported extension.

The Makefile packages all supported files into a Maxmod soundbank. If a stage
track is missing, `music.c` falls back to `moonline`. Keep songs and samples
small to fit the DS memory budget.

## 12. Build and test

Install BlocksDS and the Wonderful Toolchain, then run:

```sh
make clean
make
```

The output should be `Moonline.nds`. The project archive includes the unchanged
original ROM at `downloads/Moonline-original.nds`; that file is a backup, not
the newly compiled game.

A practical test order is:

1. Test Up/Down and Left/Right using both the D-pad and touch arrows.
2. Catch small, average, and big fish; check Bluegill gives 5, 9, and 16 coins.
3. Open the Fish Log and check the species count and best size.
4. Visit all ten locations and confirm their fish and scenery differ.
5. Buy every rod and bait upgrade.
6. Catch a fish, save, close/reopen the ROM, and check the log, basket, money,
   rod, bait, day, location, and unlocks.
7. Test your music in an emulator and, where possible, on a real DS.

The source changes can be inspected and host-tested, but this environment does
not have the BlocksDS/Wonderful cross-compilation toolchain. Build the `.nds`
with BlocksDS on your own machine before using it on hardware.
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
