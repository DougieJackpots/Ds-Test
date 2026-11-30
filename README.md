# Moonline

Moonline is a Nintendo DS homebrew fishing game written in C with BlocksDS and libnds. Fish in a low-poly 3D world on the top screen and use the touchscreen interface for your reel, travel map, fish log, and night market.

## Play

1. Choose **Start Fishing**. Use the **D-pad** or the touchscreen arrows to look left/right and tilt the view up/down. Aim the marker at a dark-blue patch and tap **Cast** or press **A**. These hotspots make bites faster and rare fish more likely.
2. When **BITE!** appears, tap the reel or press **A** to set the hook.
3. Hold the reel or **A** to bring the fish closer. Release when tension gets high so the line can relax, then reel again.
4. A fishing day lasts **10 minutes**. At nightfall the Night Market opens. Sell your catch, upgrade your rod and bait, and start another day.
5. Spend coins on travel passes to unlock new locations. Each location has eight fish and its own palette and scenery. The Fish Log records each species you catch.

**X** opens Travel, **Y** opens the Fish Log, **Start** opens the market or ends the current day, and **B** goes back where available. Use **Left** and **Right** to aim before casting or turn Fish Log pages.

### Locations

The original six places are Willow Pond, Copper River, Sunbreak Beach, Lantern Reef, Frostglass Lake, and Moon Sea. This version adds **Mosslight Marsh** (cypress trees, reeds, fireflies) and **Emberfall Caldera** (obsidian cliffs, glowing lava seams), with eight new fish at each location.

## Saving and fixing save problems

The game writes two alternating files, `fat:/moonline-a.sav` and `fat:/moonline-b.sav`. Each has a generation number and checksum, so if the newest write is damaged the game can fall back to the other slot. The updated save format also records the current day clock and unsold basket, and it can still read the older Moonline save format.

Progress is checkpointed after a fish is landed, when travelling, after selling fish or buying gear, at nightfall, when starting a new day, and every 30 seconds while fishing. The bottom-screen message tells you whether the write succeeded.

Saving needs writable DLDI/FAT storage:

- **Flashcart:** use a flashcart with a working DLDI driver and a writable FAT-formatted microSD card.
- **Emulator:** enable a writable SD/FAT or DLDI filesystem in the emulator. A normal emulator save-state is separate from the game's `.sav` files.
- **No storage detected:** the game still runs, but its in-game save feature cannot write. Check DLDI support, the SD card's filesystem, and write protection.
- **Save failed:** make sure the card is not full or write-protected. Keep both `moonline-a.sav` and `moonline-b.sav`; they are the recovery pair. Back them up before replacing the ROM or experimenting with new builds.

## Add your own music

Music is optional in the source tree until you provide a track. The project is set up for BlocksDS **Maxmod** music. It supports tracker modules in **XM, MOD, S3M, and IT** formats; MP3/OGG are not supported by this playback path, and long WAV songs are not suitable for the DS.

1. Put your main track in `assets/music/` and name it `moonline.xm` (or `.mod`, `.s3m`, `.it`).
2. Build with BlocksDS installed. The Makefile packages the track into a Maxmod soundbank and selects the Maxmod-enabled ARM7 core automatically.
3. For different music in each place, add optional files named `pond.xm`, `river.xm`, `beach.xm`, `reef.xm`, `ice.xm`, `moon.xm`, `marsh.xm`, or `caldera.xm`. If a stage track is missing, the game uses `moonline.xm`.
4. If your music is MP3/WAV, use a tracker such as OpenMPT to recreate or convert it to a supported module format, then listen to the result on a DS/emulator. Keep modules and samples small to fit the DS memory budget.

Only use music you made yourself or have permission to include.

## Build

Install [BlocksDS](https://blocksds.skylyrac.net/docs/setup/) and run:

```sh
make
```

The build produces `Moonline.nds`. Set `BLOCKSDS` and `WONDERFUL_TOOLCHAIN` if your SDK uses non-default paths. `MMUTIL` can be overridden if the Maxmod utility is installed somewhere else. Without `assets/music/moonline.*`, the game builds without music and uses the minimal ARM7 core.

`downloads/Moonline-original.nds` is the unchanged ROM from the uploaded archive. It does not include these source updates; build the project to create the updated ROM.

If DeSmuME starts with black screens, switch the CPU mode from JIT to Interpreter.

## Project layout

- `source/game.c` — locations, fish data, catch probabilities, fishing/fight logic, gear, travel, and day cycle.
- `source/game.h` — shared game structures, enums, and limits.
- `source/main.c` — Nintendo DS input, touchscreen menus, UI drawing, game loop, and save checkpoints.
- `source/scene.c` — low-poly 3D scene rendering for each location.
- `source/save.c` — two-slot, checksummed FAT save format and older-save migration.
- `source/music.c` / `source/music.h` — optional Maxmod background music and per-location track selection.
- `assets/music/` — put your own tracker music here.

See [GUIDE.md](GUIDE.md) for a beginner-friendly explanation of how the code fits together and how to extend it.
