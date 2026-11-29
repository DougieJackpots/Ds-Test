# Moonline

A Nintendo DS homebrew fishing game. Fish in 3D on the top screen and control your reel, map, fish log, and night market on a wood-and-brass touchscreen interface.

## Play

[Download Moonline.nds](https://raw.githubusercontent.com/DougieJackpots/Ds-Test/main/downloads/Moonline.nds) and open it in a Nintendo DS emulator or run it from a homebrew-compatible flashcart.

1. Choose **Start Fishing** on the title screen. Use the **D-pad** or hold the touchscreen arrows to look left and right or tilt the view slightly up and down. Aim the marker at a dark blue patch and tap **Cast** or press **A**. Fish bite sooner in these patches, and rare fish are more likely.
2. When **BITE!** appears, tap the reel or press **A** again to set the hook.
3. Hold the reel or **A** to bring the fish closer. Release when tension turns red, then reel again once the line has slack.
4. Each fishing day lasts **10 minutes**. Watch the sun set and the stars come out. At nightfall the **Night Market** opens automatically so you can sell your catch, upgrade your rod and bait, and start a new day. A better rod reels faster and controls tension. Better bait gets bites faster and improves your odds of hooking rare fish.
5. Stay where you are or spend your earnings on a one-time travel pass to unlock a new location. You can choose tomorrow’s spot from the market, or travel during the day. Each spot has eight species, from Bluegill at Willow Pond to Lunar Leviathan in the Moon Sea. Your **Fish Log** records every species you land.

**X** opens Travel, **Y** opens the Fish Log, **Start** opens the market or starts a new day, and **B** goes back where available. Use **Left** and **Right** to aim before a cast or turn the Fish Log pages.

Starting a new day sells any remaining fish and saves your progress if writable FAT storage is available. On hardware that usually means a DLDI-enabled flashcart. In an emulator, saving requires compatible virtual SD or DLDI storage. The game can also run without a save device.

If DeSmuME starts with black screens, switch the CPU mode from JIT to Interpreter.

## Build

Install [BlocksDS](https://blocksds.skylyrac.net/docs/setup/) and run `make`. The build produces `Moonline.nds`. Set `BLOCKSDS` and `WONDERFUL_TOOLCHAIN` if your SDK uses non-default paths.
