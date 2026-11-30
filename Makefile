# Paths to the BlocksDS SDK and Wonderful Toolchain. Override these if installed elsewhere.
export BLOCKSDS ?= /opt/blocksds/core
export WONDERFUL_TOOLCHAIN ?= /opt/wonderful

# Prefix for the ARM9 cross compiler and binutils.
CROSS := $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-
NDS := $(BLOCKSDS)/libs/libnds
MMUTIL ?= $(BLOCKSDS)/tools/mmutil/mmutil
ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_minimal.elf

# Nintendo DS ARM946E-S target and compiler configuration.
ARCH := -mthumb -mcpu=arm946e-s+nofp
SPECS := -specs=$(BLOCKSDS)/sys/crts/ds_arm9.specs
CFLAGS := $(ARCH) $(SPECS) -D__NDS__ -D__BLOCKSDS__ -DARM9 \
          -I$(NDS)/include -I$(BLOCKSDS)/libs/maxmod/include \
          -O2 -Wall -Wextra -ffunction-sections -fdata-sections

# Music is optional. Maxmod is enabled only when the main theme exists.
MUSIC_MAIN := $(firstword $(wildcard assets/music/moonline.mod assets/music/moonline.xm assets/music/moonline.s3m assets/music/moonline.it))
MUSIC_FILES := $(wildcard assets/music/*.mod assets/music/*.xm assets/music/*.s3m assets/music/*.it assets/music/*.wav)
AUDIO_OBJECTS :=
AUDIO_LIBS :=
ifneq ($(strip $(MUSIC_MAIN)),)
CFLAGS += -DHAVE_MUSIC
ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_maxmod.elf
AUDIO_OBJECTS := build/soundbank.o
AUDIO_LIBS := -lmm9
endif

# Compile every C source file from source/ into the ARM9 program.
OBJECTS := $(patsubst source/%.c,build/%.o,$(wildcard source/*.c))

.PHONY: all clean
all: Moonline.nds

# Package the ARM9 program, ARM7 helper, and banner/icon into the DS ROM.
Moonline.nds: build/moonline.elf assets/moonline.gif Makefile
	$(BLOCKSDS)/tools/ndstool/ndstool -c $@ -9 $< -7 $(ARM7ELF) -b assets/moonline.gif "Moonline;A Nintendo DS fishing game;DougieJackpots"

# Link against libnds and add the Maxmod library only when audio is enabled.
build/moonline.elf: $(OBJECTS) $(AUDIO_OBJECTS)
	$(CROSS)gcc $(ARCH) $(SPECS) -o $@ $^ -L$(NDS)/lib -L$(BLOCKSDS)/libs/maxmod -L$(BLOCKSDS)/libs/maxmod/lib -Wl,--gc-sections -Wl,--start-group $(AUDIO_LIBS) -lnds9 -lm -lc -Wl,--end-group

# Compile one C file and generate dependency data for header changes.
build/%.o: source/%.c $(if $(MUSIC_MAIN),source/soundbank.h)
	mkdir -p build
	$(CROSS)gcc $(CFLAGS) -MMD -MP -c $< -o $@

ifneq ($(strip $(MUSIC_MAIN)),)
# Convert supported music modules and WAV effects into one Maxmod soundbank.
build/soundbank.bin: $(MUSIC_FILES) Makefile
	mkdir -p build
	$(MMUTIL) -d -D $(MUSIC_FILES) -o $@ -h source/soundbank.h

# mmutil generates the MOD_* constants included by music.c.
source/soundbank.h: build/soundbank.bin
	@test -f $@ || { echo "Maxmod did not generate source/soundbank.h"; exit 1; }

# Embed the generated soundbank binary into the ARM9 executable.
build/soundbank.o: build/soundbank.bin
	cd build && $(CROSS)ld -r -b binary -o soundbank.o soundbank.bin
endif

# Remove generated objects, binaries, and the generated soundbank header.
clean:
	rm -rf build Moonline.nds
	if [ -f source/soundbank.h ]; then rm -f source/soundbank.h; fi

-include $(OBJECTS:.o=.d)
