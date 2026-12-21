#
# Makefile for Apple //e Emulator (curses and GL versions)
#
# Targets:
#   make              (or make apple2e)  - build curses version
#   make apple2eg     (or make gl)       - build SGI / RS6000 GL version
#   make all                             - build both versions
#   make clean                           - remove build artifacts
#   make dist                            - create source tarball
#
# Notes:
#   On SGI systems OPT should be:
#     OPT = -O -Olimit 1500
#   On Sun systems (and those without beep()) add -DNOBEEP to OPT.
#   If your system does not support the time system calls add -DNOTIME to OPT.
#   If your system uses <ncurses.h> instead of <curses.h> add -DUSE_NCURSES
#     to OPT and override CURSES_LIB=-lncurses if needed.
#

CC         = cc
OPT        = -O
GL_OPT     = $(OPT)

CURSES_LIB = -lcurses -ltermcap
GL_LIB     = -lgl_s

COMMON_SRC = main.c 6502.c mega2.c debug.c extras.c
GL_SRC     = graphics.c

OBJ        = main.o 6502.o mega2.o debug.o extras.o
GL_OBJ     = main_gl.o 6502_gl.o mega2_gl.o debug_gl.o extras_gl.o graphics_gl.o

.PHONY: all gl clean dist

apple2e: $(OBJ)
	$(CC) $(OPT) -o apple2e $(OBJ) $(CURSES_LIB)
	strip apple2e

gl: apple2eg

apple2eg: $(GL_OBJ)
	$(CC) $(GL_OPT) -o apple2eg $(GL_OBJ) $(GL_LIB)
	strip apple2eg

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

# GL modules (separate *_gl.o names prevent mixing -DUSE_GL and curses objects)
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
graphics_gl.o: graphics.c apple.h
	$(CC) -c $(GL_OPT) -DUSE_GL -o graphics_gl.o graphics.c

FILES = Makefile apple.h $(COMMON_SRC) $(GL_SRC) pri.font alt.font

clean:
	rm -f $(OBJ) $(GL_OBJ) apple2e apple2eg

