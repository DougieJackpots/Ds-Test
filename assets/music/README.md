# Moonline music files

Put your main background track here and name it `moonline.xm`.

Supported tracked music formats are XM, MOD, S3M, and IT. The build uses
BlocksDS Maxmod to package these into the Nintendo DS soundbank. MP3 and OGG
files cannot be played directly by this setup. For a WAV/MP3 recording, open
or recreate the music in a tracker such as OpenMPT and export it as XM (or
another supported tracker format).

Optional location tracks use these exact file names:

- `pond.xm`, `river.xm`, `beach.xm`, `reef.xm`
- `ice.xm`, `moon.xm`, `marsh.xm`, `caldera.xm`

If a location-specific file is absent, the game uses `moonline.xm` instead.
Keep the module reasonably small: the DS has limited memory, and all tracks
are packaged into the ROM. Only include music you composed or have permission
to use.
