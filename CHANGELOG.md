# Moonline update notes

## Expanded collection and presentation

- Added Glimmerdeep Cavern and Cinderheart Grotto, bringing the world to 10 locations.
- Added 16 new species, bringing the collection to 80 fish.
- Added six procedural fish markings: stripes, spots, body bands, patches, fin flashes, and speckles.
- Added moving underwater silhouettes during the wait, bite, and fight phases; full-colour fish are revealed on a successful catch.
- Added small, average, and big size classes with size-based sale prices.
- Bluegill specifically pays 5 / 9 / 16 coins for small / average / big specimens.
- The Fish Log now records catch totals and each species' best recorded length.
- Expanded the rod collection to seven visibly distinct rods and retained five bait levels.
- Rebalanced destination unlock and equipment prices.
- Styled the Fish Log as a parchment field notebook.
- Expanded the dock with underwater support posts.
- Camera regression repair: restored the original look limits (26 degrees
  horizontal and 8 degrees vertical), which keep the view inside the original
  scene framing, and restored stronger rod-position compensation so the rod
  tracks the player's foreground view while turning.
- Deep-blue casting pools now shift to a new, reproducible arrangement each day;
  the visible patches and casting checks use the same saved-day layout.
- The bobber now straddles the water surface, dips beneath it on a bite, and
  creates ripples at the waterline rather than hovering above the sea.
- The Fish Log is now available only at night. Selecting a caught species opens
  a quiet full-colour 3D specimen view with a swimming tail animation; movement
  and fishing controls are locked until the player returns to the log.

## Saving and compatibility

- Save format is now MOO3, with a larger collection bitset and per-fish records.
- MOO2 and MOO1 save files are migrated into MOO3 when loaded.
- Old discoveries are kept; old saves receive a default one-catch/average-size record for each previously discovered species.
- The two alternating FAT save slots, checksum, flush, and read-back verification remain in place.

## Preserved from the previous update

- Corrected Up/Down camera controls.
- Scattered Willow Pond lily pads.
- Existing eight locations, original fish, music support, and original ROM backup.
