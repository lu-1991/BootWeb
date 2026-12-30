ifeq ($(shell command -v aarch64-linux-gnu-gcc 2>/dev/null),)
OPENWRT_STAGING ?= $(firstword $(wildcard /home/wen/WorkBuddy/openwrt/staging_dir /home/wen/WorkBuddy/openwrt1/openwrt/staging_dir /home/wen/WorkBuddy/openwrt1/immortalwrt-wen/staging_dir))
export STAGING_DIR ?= $(OPENWRT_STAGING)
CROSS_COMPILE ?= $(dir $(firstword $(wildcard $(OPENWRT_STAGING)/toolchain-*/bin/aarch64-openwrt-linux-musl-gcc)))aarch64-openwrt-linux-musl-
else
CROSS_COMPILE ?= aarch64-linux-gnu-
endif
ifeq ($(origin CC),default)
CC := $(CROSS_COMPILE)gcc
endif
OBJCOPY := $(CROSS_COMPILE)objcopy
LINUX_CC ?= $(CC)

CFLAGS := -Os -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
	-mstrict-align -mgeneral-regs-only -ffixed-x18 -Wall -Wextra -Werror
LDFLAGS := -nostdlib -static -Wl,--no-warn-rwx-segments -T bootweb.ld

SRCS_C := hw.c ubi_flash.c eth_httpd.c main.c
OBJS := start.o $(SRCS_C:.c=.o)
OBJS_G7615 := start.g7615.o $(SRCS_C:.c=.g7615.o)
OBJS_133 := start.133.o $(SRCS_C:.c=.133.o)
OBJS_SG350H := start.sg350h.o $(SRCS_C:.c=.sg350h.o)
OBJS_SG679Z := start.sg679z.o $(SRCS_C:.c=.sg679z.o)

all: bootweb.uImage bootweb-g7615.uImage bootweb-133.uImage bootweb-sg350h.uImage bootweb-sg679z.uImage ctl/zx_bootweb_ctl ctl/zx_bootweb_ctl_ponwrt

%.o: %.c hw.h webui.h
	$(CC) $(CFLAGS) -c $< -o $@

start.o: start.S
	$(CC) $(CFLAGS) -c $< -o $@

%.g7615.o: %.c hw.h webui.h eth_zx279132_hw.h
	$(CC) $(CFLAGS) -DSOC_ZX279132 -c $< -o $@

start.g7615.o: start.S
	$(CC) $(CFLAGS) -c $< -o $@

%.133.o: %.c hw.h webui.h eth_zx279133_hw.h
	$(CC) $(CFLAGS) -DSOC_ZX279133 -c $< -o $@

start.133.o: start.S
	$(CC) $(CFLAGS) -c $< -o $@

# SG350H: ZX279133 SoC (reuse 133 low-level drivers) + SG350H partition layout
%.sg350h.o: %.c hw.h webui.h eth_zx279133_hw.h
	$(CC) $(CFLAGS) -DSOC_ZX279133 -DSOC_SG350H -c $< -o $@

start.sg350h.o: start.S
	$(CC) $(CFLAGS) -c $< -o $@

# SG679Z: ZX279133 + Denali NAND (like SG350H), distinct SG679Z mtd/GPIO layout
%.sg679z.o: %.c hw.h webui.h eth_zx279133_hw.h
	$(CC) $(CFLAGS) -DSOC_ZX279133 -DSOC_SG350H -DSOC_SG679Z -c $< -o $@

start.sg679z.o: start.S
	$(CC) $(CFLAGS) -c $< -o $@

bootweb.elf: $(OBJS) bootweb.ld
	$(CC) $(CFLAGS) $(OBJS) $(LDFLAGS) -o $@

bootweb.bin: bootweb.elf
	$(OBJCOPY) -O binary $< $@

bootweb.uImage: bootweb.bin mkimage_standalone.py
	python3 mkimage_standalone.py bootweb.bin $@ 0x8f000000 "F7610U BootWeb"

bootweb-g7615.elf: $(OBJS_G7615) bootweb.ld
	$(CC) $(CFLAGS) $(OBJS_G7615) $(LDFLAGS) -o $@

bootweb-g7615.bin: bootweb-g7615.elf
	$(OBJCOPY) -O binary $< $@

bootweb-g7615.uImage: bootweb-g7615.bin mkimage_standalone.py
	python3 mkimage_standalone.py bootweb-g7615.bin $@ 0x8f000000 "G7615 BootWeb"

bootweb-133.elf: $(OBJS_133) bootweb.ld
	$(CC) $(CFLAGS) $(OBJS_133) $(LDFLAGS) -o $@

bootweb-133.bin: bootweb-133.elf
	$(OBJCOPY) -O binary $< $@

bootweb-133.uImage: bootweb-133.bin mkimage_standalone.py
	python3 mkimage_standalone.py bootweb-133.bin $@ 0x8f000000 "ZX133 BootWeb"

bootweb-sg350h.elf: $(OBJS_SG350H) bootweb.ld
	$(CC) $(CFLAGS) $(OBJS_SG350H) $(LDFLAGS) -o $@

bootweb-sg350h.bin: bootweb-sg350h.elf
	$(OBJCOPY) -O binary $< $@

bootweb-sg350h.uImage: bootweb-sg350h.bin mkimage_standalone.py
	python3 mkimage_standalone.py bootweb-sg350h.bin $@ 0x8f000000 "SG350H BootWeb"

bootweb-sg679z.elf: $(OBJS_SG679Z) bootweb.ld
	$(CC) $(CFLAGS) $(OBJS_SG679Z) $(LDFLAGS) -o $@

bootweb-sg679z.bin: bootweb-sg679z.elf
	$(OBJCOPY) -O binary $< $@

bootweb-sg679z.uImage: bootweb-sg679z.bin mkimage_standalone.py
	python3 mkimage_standalone.py bootweb-sg679z.bin $@ 0x8f000000 "SG679Z BootWeb"

ctl/zx_bootweb_ctl: ctl/zx_bootweb_ctl.c
	$(LINUX_CC) -Os -s -static -Wall -Wextra -Werror $< -o $@

ctl/zx_bootweb_ctl_ponwrt: ctl/zx_bootweb_ctl.c
	$(LINUX_CC) -DPONWRT_FIRMWARE -Os -s -static -Wall -Wextra -Werror $< -o $@

clean:
	rm -f *.o *.elf *.bin bootweb.uImage bootweb-g7615.uImage bootweb-133.uImage bootweb-sg350h.uImage bootweb-sg679z.uImage ctl/zx_bootweb_ctl ctl/zx_bootweb_ctl_ponwrt

.PHONY: all clean
