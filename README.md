# Moonline

Moonline is a Nintendo DS homebrew fishing game written in C with BlocksDS and
libnds. The top screen shows a low-poly fishing world; the touchscreen contains
the controls, travel map, Fish Log, and night market.

## Play

1. Choose **Start Fishing**. Use the D-pad or touchscreen arrows to look around.
   Up looks up and Down looks down. Aim at a dark-blue water patch and press A
   or tap the cast control.
2. Watch for a moving dark fish shadow under the bobber. When **BITE!** appears,
   press A or tap the reel to set the hook.
3. Hold A to reel. Release when tension gets high so the line can relax.
4. A day lasts ten in-game minutes. At night, sell the basket and buy upgrades.
5. Unlock new destinations with coins. Each of the ten locations has eight
   collectible fish. Deep-blue fishing pools move to a new layout each day.

## What's in this edition

- **80 fish across 10 locations**, including Glimmerdeep Cavern and Cinderheart
  Grotto.
- Fish models use stripes, spots, bands, patches, fin flashes, and speckles.
  The fish remains a dark swimming silhouette under the water until caught.
- Three size classes affect sale value. Bluegill sells for **5 coins small**,
  **9 coins average**, and **16 coins big**.
- The Fish Log records discovered species, catch totals, and each species'
  largest recorded length.
- Seven visibly different rod colour styles and five bait levels, with revised
  travel and upgrade prices.
- A parchment field-notebook Fish Log that opens at night, with tappable caught
  species and an animated full-colour 3D specimen view.
- Deep-blue casting pools change position each day, and the bobber now sits in
  the water and dips below the surface when a fish bites.
- Scattered Willow Pond lily pads, a wider supported dock, and restored camera
  limits to keep the original pond framing.
- The previous vertical control correction, optional Maxmod music, and
  two-slot checksummed saving are preserved.

## Saving

The game uses two alternating FAT save files:

- `fat:/moonline-a.sav`
- `fat:/moonline-b.sav`

Each write includes a generation number and checksum, is flushed, and is read
back for verification. The current MOO3 format saves the 80-species collection,
catch counts, best lengths, basket, coins, gear, day, and unlocked locations.
It also migrates older MOO2 and MOO1 saves. Old discovered fish are retained;
older formats did not keep individual catch counts or sizes, so those records
start as one average-sized catch.

Saving requires writable DLDI/FAT storage. On a flashcart, use a working DLDI
driver and writable FAT microSD. In an emulator, enable writable SD/FAT or
DLDI storage. The emulator's save-state feature is separate from the game's
`.sav` files. Keep both Moonline save files together and back them up before
replacing ROMs or experimenting with new builds.

## Add your music

The optional Maxmod setup supports XM, MOD, S3M, and IT tracker modules, not
MP3 or OGG directly. Put the main theme in `assets/music/moonline.xm` (or another
supported extension), then build with BlocksDS. Location tracks can be named
`pond`, `river`, `beach`, `reef`, `ice`, `moon`, `marsh`, `caldera`, `cavern`,
or `cinder_grotto`. A missing stage track falls back to the main theme.
Only use music you made yourself or have permission to include.

## Build

Install [BlocksDS](https://blocksds.skylyrac.net/docs/setup/) and run:

```sh
make clean
make
```

The build creates `Moonline.nds`. Set `BLOCKSDS` and `WONDERFUL_TOOLCHAIN` if
your SDK is installed outside the default paths. The uploaded original ROM is
kept separately at `downloads/Moonline-original.nds`; it is not rebuilt by this
source project.

## Project files

- `source/game.c` and `source/game.h` — gameplay data, fish, stages, sizes,
  prices, gear, and fishing rules.
- `source/scene.c` and `source/scene.h` — low-poly scenery, fish models,
  underwater silhouettes, dock, and camera rendering.
- `source/main.c` — controls, lower-screen interface, menus, and save triggers.
- `source/save.c` and `source/save.h` — redundant FAT saves and old-save migration.
- `source/music.c` and `source/music.h` — optional Maxmod music selection.
- `source/font.h` — pixel-font bitmap data.

See [GUIDE.md](GUIDE.md) for a commented tour of the code and instructions for
adding fish, stages, music, rods, designs, and save fields.
