
/*
 *apple.h -- Globals' xdefs and equates for system calls for Apple ][ Emulator
 */

#define A2E_VERSION  "2.10"


/* Character which ends the emulation: */

#define		MEGAQUITKEY		001		/* Control-A */

/* XENIX/BSD - Compatible includes: */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#ifndef isalpha
#include <ctype.h>
#endif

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

extern FILE *disk1;
extern int disk1_sectors ;
extern int disk1_po_order;
extern FILE *disk2;  
extern int disk2_sectors;
extern int disk2_po_order;
extern FILE *s6d1;
extern int s6d1_sectors;
extern int s6d1_po_order;
extern FILE *s6d2;
extern int s6d2_sectors;
extern int s6d2_po_order;
extern FILE *s5d1;
extern int s5d1_sectors;
extern int s5d1_po_order;
extern FILE *s5d2;
extern int s5d2_sectors;
extern int s5d2_po_order;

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
extern int area[256];
extern int modetable[8][64];
extern void speedinit(void);
extern FILE *open_disk_image(const char *filename, int *is_prodos_order, int *nsectors);
