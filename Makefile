.PHONY: all bootweb flasher dist clean

all: bootweb flasher

bootweb:
	$(MAKE) -C bootweb all

flasher: bootweb
	$(MAKE) -C windows-flasher all

dist: bootweb
	mkdir -p dist
	cp bootweb/bootweb.uImage dist/bootweb.uImage
	cp bootweb/bootweb-g7615.uImage dist/bootweb-g7615.uImage
	cp bootweb/bootweb-133.uImage dist/bootweb-133.uImage
	cp bootweb/bootweb-sg350h.uImage dist/bootweb-sg350h.uImage
	cp bootweb/bootweb-sg679z.uImage dist/bootweb-sg679z.uImage
	cp bootweb/ctl/zx_bootweb_ctl dist/zx_bootweb_ctl
	cp bootweb/ctl/zx_bootweb_ctl_ponwrt dist/zx_bootweb_ctl_ponwrt
	$(MAKE) -C windows-flasher dist OUT_DIR="$(abspath dist)"

clean:
	$(MAKE) -C bootweb clean
	$(MAKE) -C windows-flasher clean
	rm -rf dist
