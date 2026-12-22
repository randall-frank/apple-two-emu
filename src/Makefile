#
# Makefile for Apple //e Emulator (curses and SDL/GL versions)
#
# Targets:
#   make curses       (or make apple2e)  - build curses version
#   make sdl          (or make apple2eg) - build SDL/GL version
#   make all                             - build both versions
#   make clean                           - remove build artifacts
#   make bin                             - update the bin directory with exes
#
# Notes:
#   If your system does not support the time system calls add -DNOTIME to OPT.
#   If your system uses <ncurses.h> instead of <curses.h> add -DUSE_NCURSES
#     to OPT and override CURSES_LIB=-lncurses if needed.
#

CC         = cc
OPT        = -O
GL_OPT     = $(OPT)

CURSES_LIB = -lcurses -ltermcap
GL_LIB     = -lSDL2

COMMON_SRC = main.c 6502.c mega2.c debug.c extras.c
GL_SRC     = graphics.c

OBJ        = main.o 6502.o mega2.o debug.o extras.o
GL_OBJ     = main_gl.o 6502_gl.o mega2_gl.o debug_gl.o extras_gl.o \
			graphics_gl.o graphics_fonts.o

.PHONY: all curses sdl clean info

info:
	@echo "Usage: make [all|sdl|curses|clean]\n"
	@echo "all - build both curses and sdl versions"
	@echo "curses - build the curses binary 'apple2e'"
	@echo "sdl - build the SDL binary 'apple2eg'"
	@echo "clean - clean the build directory\n"

curses: apple2e

sdl: apple2eg

apple2e: $(OBJ)
	$(CC) $(OPT) -o apple2e $(OBJ) $(CURSES_LIB)
	strip $@
	cp $@ ../bin

apple2eg: $(GL_OBJ)
	$(CC) $(GL_OPT) -o apple2eg $(GL_OBJ) $(GL_LIB)
	strip $@

all: apple2e apple2eg

# Curses modules
main.o: main.c apple.h
	$(CC) -c $(OPT) -o main.o main.c
6502.o: 6502.c apple.h
	$(CC) -c $(OPT) -o 6502.o 6502.c
mega2.o: mega2.c apple.h
	$(CC) -c $(OPT) -o mega2.o mega2.c
debug.o: debug.c apple.h
	$(CC) -c $(OPT) -o debug.o debug.c
extras.o: extras.c apple.h
	$(CC) -c $(OPT) -o extras.o extras.c

# SDL/GL modules (separate *_gl.o names prevent mixing -DUSE_GL and curses objects)
main_gl.o: main.c apple.h
	$(CC) -c $(GL_OPT) -DUSE_GL -o main_gl.o main.c
6502_gl.o: 6502.c apple.h
	$(CC) -c $(GL_OPT) -DUSE_GL -o 6502_gl.o 6502.c
mega2_gl.o: mega2.c apple.h
	$(CC) -c $(GL_OPT) -DUSE_GL -o mega2_gl.o mega2.c
debug_gl.o: debug.c apple.h
	$(CC) -c $(GL_OPT) -DUSE_GL -o debug_gl.o debug.c
extras_gl.o: extras.c apple.h
	$(CC) -c $(GL_OPT) -DUSE_GL -o extras_gl.o extras.c
graphics_gl.o: graphics_sdl.c apple.h
	$(CC) -c $(GL_OPT) -DUSE_GL -o graphics_gl.o graphics_sdl.c
graphics_fonts.o: graphics_fonts.c
	$(CC) -c $(GL_OPT) -DUSE_GL -o graphics_fonts.o graphics_fonts.c

graphics_fonts.c: pri.font alt.font build_font.c
	$(CC) build_font.c -o build_font
	./build_font
	rm build_font

clean:
	rm -f *.obj *.o apple2e apple2eg graphics_fonts.c
