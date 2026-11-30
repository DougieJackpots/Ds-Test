# Moonline music files

Place your main background track here as `moonline.xm` (or `.mod`, `.s3m`,
`.it`). This main theme is the fallback for any location without its own track.

BlocksDS Maxmod accepts tracker modules in XM, MOD, S3M, and IT formats in this
project. MP3 and OGG files are not played directly. Recreate or convert music
with a tracker such as OpenMPT, then export a supported module. Keep module
samples and file sizes small because Nintendo DS memory is limited.

Optional location tracks use these lowercase file names:

- `pond.xm` — Willow Pond
- `river.xm` — Copper River
- `beach.xm` — Sunbreak Beach
- `reef.xm` — Lantern Reef
- `ice.xm` — Frostglass Lake
- `moon.xm` — Moon Sea
- `marsh.xm` — Mosslight Marsh
- `caldera.xm` — Emberfall Caldera
- `cavern.xm` — Glimmerdeep Cavern
- `cinder_grotto.xm` — Cinderheart Grotto

The Makefile packages all supported files in this folder into the Maxmod
soundbank. A missing location track automatically falls back to `moonline`.
Only include music that you composed or have permission to use.
