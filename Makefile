#
# Makefile for Apple //e Emulator (curses and SDL/GL versions)
#

DISK_IMAGES = CDROM PRODOS PRODOS.IMAGE.D1 PRODOS.IMAGE.D2 s6d1 s6d2


.PHONY: clean info curses sdl disks

info:
	@echo "Usage: make [sdl|curses|clean]\n"
	@echo "curses - build the curses binary 'apple2e'"
	@echo "sdl - build the SDL binary 'apple2eg'"
	@echo "clean - clean the build directory\n"

curses: bin disks
	$(MAKE) -C src curses

sdl: bin disks
	$(MAKE) -C src sdl

bin:
	mkdir bin

disks:
	for disk in $(DISK_IMAGES); do \
		cp disks/$$disk bin; \
	done

clean:
	$(MAKE) -C src clean
	rm -rf bin
