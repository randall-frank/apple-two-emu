
/*
 *apple.h -- Globals' xdefs and equates for system calls for Apple ][ Emulator
 */

#define A2E_VERSION  "2.30"


/* Character which ends the emulation: */

#define		MEGAQUITKEY		001		/* Control-A */

/* XENIX/BSD - Compatible includes: */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifndef isalpha
#include <ctype.h>
#endif

#ifndef _WIN32

#include <unistd.h>

#ifdef USE_GL
#ifndef CBREAK
#include <sgtty.h>
#endif
#endif

#ifndef TIOCGETP
#include <sys/ioctl.h>
#endif

#ifndef O_NDELAY
#include <fcntl.h>
#endif

#endif

#define BYTE unsigned char
#define ADDR int

#ifdef USE_GL
#define WRAP_PRINTF printf
#else
#define WRAP_PRINTF printw
#endif


/* 6502 Globals: */
extern int A,X,Y,P,S;
extern ADDR PPC;


/* Emulation Globals: */
extern BYTE MMemory[];
extern BYTE AMemory[];
extern BYTE Rom[];
extern BYTE RamRead;
extern BYTE RamWrite;
extern BYTE Bank2Enable;
extern int  cycles[];
extern int  dosver;

/* global variables for //e emulation */
extern int slotcxROM;
extern int slotc3ROM;
extern int RAMRD;
extern int RAMWRT;
extern int STORE80;
extern int PAGE2;
extern int HIRES;
extern int ALTZP;
extern int DHGR;
extern int ALTCHAR;
extern int TEXT;
extern int MIXED;
extern int BUTTON0;
extern int BUTTON1;
extern int VID80;
extern int PDL0;    /* paddle counters which condition c06x flags */
extern int PDL1;
extern float paddle0;   /* current paddle positions [0,1] */
extern float paddle1;

/* Disk image structure */
typedef struct {
    FILE *fp;
    int sectors;
    int po_order;
    char filename[512];
} Disk;

extern Disk s7d1;
extern Disk s7d2;
extern Disk s6d1;
extern Disk s6d2;
extern Disk s5d1;
extern Disk s5d2;

extern BYTE MegaRand;
extern BYTE MegaLastKey;
extern BYTE MegaQuitDetect;
extern int DebugSingle;
extern int DebugTrace;
extern ADDR DebugBreak;
extern int BeepNoise; 

/* Apple ROM Contents: */

extern BYTE MegaGetMem(ADDR addr);
extern BYTE GetC000(ADDR addr);

/* Termcap stuff: */

extern void Rsoftswitches(void);
extern void Debugger(void);
extern void MegaShutDown(void);
extern void MegaStartUp(void);
extern void MegaPutMem(ADDR addr, BYTE byte);

extern void prodos(void);
extern void dos33(void);
extern void bootdos33(void);
extern void bootprodos(void);

extern void CPUShutDown(void);
extern void CPUReset(void);
extern void CPUExecute(void);
extern void CPUInterrupt(int assert);
extern int CPUPendingIrq(void);
extern uint64_t CPUCycles(void);

#ifdef USE_GL
/* Graphics globals */

extern short tpage[];
extern short hgr1[];
extern short hgr2[];
extern int   hgr_tab[];
extern short pri_charset[][56];
extern short alt_charset[][56];

/* Graphics routines */
extern void makenoise(void);
extern int  grBUTTON(ADDR addr);
extern void grC070(void);
extern void do_event(void);
extern void init_graphics(void);
extern void grTEXT(int data, int y, int x, int col80);
extern void grHGR(ADDR addr, BYTE data);
#endif

extern void doclock(void);
extern void dounix(void);
extern void setupstates(void);
extern int readstate;
extern int writestate;
extern int modetable[8][64];
extern void speedinit(void);

#define RAM_PAGES_ZPSTACK 0
#define RAM_PAGES_NORMAL  1
#define RAM_PAGES_TEXT    2
#define RAM_PAGES_HGR1    3
#define RAM_PAGES_HGR2    4
#define RAM_PAGES_CXXX    5
#define RAM_PAGES_DXXX    6
#define RAM_PAGES_EFXXX   7
extern int area[256];  /* page classification table */

extern int open_disk_image(const char *filename, Disk *disk);
extern int close_disk_image(Disk *disk);

/* Platform specific functions */
extern void local_sleep(int s);
extern void local_putstr(char *buffer);
extern void local_getstr(char *buffer, int len);
extern void local_refresh(void);
extern char local_console_check_char(void);
extern void local_usleep(uint64_t usec);
extern uint64_t local_uticks(void);

/* Windows specific functions */
extern int WinGetPendingKey(char *data);
extern uint64_t WinUTicks(void);
extern void WinUSleep(uint64_t microseconds);
