export BLOCKSDS ?= /opt/blocksds/core
export WONDERFUL_TOOLCHAIN ?= /opt/wonderful
CROSS := $(WONDERFUL_TOOLCHAIN)/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-
NDS := $(BLOCKSDS)/libs/libnds
ARCH := -mthumb -mcpu=arm946e-s+nofp
SPECS := -specs=$(BLOCKSDS)/sys/crts/ds_arm9.specs
CFLAGS := $(ARCH) $(SPECS) -D__NDS__ -D__BLOCKSDS__ -DARM9 -I$(NDS)/include -O2 -Wall -Wextra -ffunction-sections -fdata-sections
OBJECTS := $(patsubst source/%.c,build/%.o,$(wildcard source/*.c))

.PHONY: all clean
all: Moonline.nds

Moonline.nds: build/moonline.elf assets/moonline.gif Makefile
	$(BLOCKSDS)/tools/ndstool/ndstool -c $@ -9 $< -7 $(BLOCKSDS)/sys/arm7/main_core/arm7_minimal.elf -b assets/moonline.gif "Moonline;A Nintendo DS fishing game;DougieJackpots"

build/moonline.elf: $(OBJECTS)
	$(CROSS)gcc $(ARCH) $(SPECS) -o $@ $^ -L$(NDS)/lib -Wl,--gc-sections -Wl,--start-group -lnds9 -lm -lc -Wl,--end-group

build/%.o: source/%.c
	mkdir -p build
	$(CROSS)gcc $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -rf build Moonline.nds

-include $(OBJECTS:.o=.d)
