Simple 1990s Apple //e Emulator
===============================
|MIT| |SCONS|

.. |MIT| image:: https://img.shields.io/badge/License-MIT-yellow.svg
   :target: https://opensource.org/licenses/MIT

.. |SCONS| image:: https://img.shields.io/badge/SCONS-red.svg
   :target: https://scons.org


.. image:: banner.png
   :alt: Splash screen banner
   :align: center


Overview
--------
In the 1980s the author had been an avid Apple //e user and developer.
By 1990, he was developing 3D graphics applications on Silicon Graphics and 
IBM RS/6000 workstations, having basically stopped using the Apple //e.  
These workstations were fairly capable machines that might be capable 
of running an Apple //e emulator run fast enough to be usable.  It also
just sounded like fun.  One day he came across some 6502 emulation code 
from Ben Koning and spent a couple of weekends getting an emulator up and 
running.

In 1990 the source code to simple curses-based emulator that could run things
like AppleWorks was released to Usenet.  A 4D120GTX came in and a graphics version
was written using IrisGL on that system (as well as some other IrisGL
machines we had in the office).  That version (2.0) was posted to Usenet in 1992.

36 years later the author retired and noticed those original sources on Asimov. 
Humorously, they still pretty much compiled and ran.  The refreshed sources
are included in this repo.  The original IrisGL was converted over to SDL2
to modernize the graphics version.

Details
-------
This is by no means a complete emulator.  It does not emulate sound,
exact timing and only emulate disk drives by intercepting block level I/O
(e.g. RWTS and ProDOS drivers).  It is more of an interesting toy.


From the Original Documentation
-------------------------------

This software package is an Apple //e emulator.  Emulation includes the 65C02 
and an extended 80 column video card.  Dos 3.3 and ProDOS are supported.  The 
emulator uses the curses package for display.

Building the Application
^^^^^^^^^^^^^^^^^^^^^^^^

The source code for the program is provided in this repo.  One need 
only clone the repo and type make to get started. To build it completely:

.. code:: bash

   make sdl
   cd bin
   ./apple2eg


On most systems make should run ok.  If not check the Makefile for flags and
syntax not permitted on your machine.  It may be necessary to specify a library 
path and/or include path on some systems.  People who have an error with the
beep() function please see the end of this document.

Two files are needed for the emulator to run.  The first is a copy of the CDROM 
from an enhanced //e.  ROMs from //c, unenhanced //e, and ][+ machines 
will NOT work.  Instructions on preparing the files are included at the end of 
this document, but a copy is included in the **disks** directory.  You must also 
provide a copy of the file PRODOS from any bootable PRODOS disk.  This must be 
a binary copy off a booting PRODOS disk transferred to the UNIX machine and 
named 'PRODOS'.  This is included in the **disks** directory as well.

You are now ready to run the emulator.  The syntax is as follows:


.. code:: bash

	apple2e [-t] [-s]


Trace (-t) mode causes the state of the processor to be printed to the standard 
error at the end of each 65C02 instruction. Silent (-s) mode defeats the 
emulation of the speaker beep.

If the emulator fails to start running check to see if any of the listed files 
are missing or named incorrectly.  The emulator will exit gracefully but will 
not tell you what is missing should it be unable to open one of these files.

The emulator will begin an apple2e boot but will NOT see any disk drives on 
power-up because of a patch placed in the ROMs to prevent complete auto-booting.  

.. note::

   To fix a booting problem the following patch is applied to the
   CDROM file after loading into memory.  FAB5:C1  This masks the emulated
   drives from the slot searching code on cold boot.  The code checks
   for a C8 at this location before attempting to patch.


Once in the emulator, to start DOS 3.3 you type: pr#6  to start PRODOS you type 
pr#7.  Remember: DOS 3.3 commands are entered in UPPER CASE!!!

While the emulator is running ctrl-A may be used to access various features:

- ctrl-A ctrl-A : Inputs a normal ctrl-A
- ctrl-A d : Enters the debugger
- ctrl-A 0 : Toggles the state of BUTTON0
- ctrl-A 1 : Toggles the state of BUTTON1

.. note::

   Until you toggle it back the button will remain pressed once you set it.
   So in Appleworks to get help  and back you: ctrl-A 0 ? ctrl-A 0 ESC
   Without the second 'ctrl-A 0' Appleworks thinks you are typing oa-ESC
   and won't allow you to exit. (Graphics users see the end of this document 
   for alternate ctrl-A schemes)


Debugger Commands
^^^^^^^^^^^^^^^^^

- q : Quit to UNIX
- l : Load a UNIX file into memory @ $2000
- t : Set a trace journal file
- d : Boot DOS 3.3
- p : Boot ProDOS
- r : Execute a power up reset (dirty power up checksum and reset)
- c : Continue execution
- s (or ret) : Single step execution
- ? (or h): This list


DOS 3.3 Emulation
^^^^^^^^^^^^^^^^^
Under DOS 3.3 there are two permanent drives at slot 6 drives 1 and 2.  If the 
files 's5d1' and/or 's5d2' are in the directory they can be accessed under DOS 
3.3 as slot 5 drives 1 and 2.
DOS 3.3 is booted by loading BOOT2 into memory (for the curious this is done by 
loading sectors in the memory range $b600-$bfff starting from track 0 sector 0 
and then jumping into BOOT2.  See Beneath Apple DOS for further discussion.) 
from the UNIX file and executing it.  So some non-standard DOS 3.3s may also be 
run (read some non-standard games which still use the $bd00 RWTS).  The emulator 
intercepts RWTS execution at $bd00.  Note: the UNIX files contain all the data 
on a DOS 3.3 5.25 disk.  However, the files are not in straight 
t0s0,t0s1,t0s2... order.  Instead the DOS 3.3 files are in PRODOS interleave 
format.  So the first 256 bytes are t0s0 but the second are t0se.  This is 
exactly the format you get by reading a DOS 3.3 disk with the PRODOS block 
scheme.  See the included program at the end of this file on how to copy your 
5.25" DOS 3.3 disks into the emulator. 

ProDOS Emulation
^^^^^^^^^^^^^^^^
Under ProDOS there are two or four drives.  Slot 6 drive 1 is a 280 block boot 
volume.  Slot 6 drive 2 is a 1024 block quasi-hard drive. If the files 's5d1' 
and/or 's5d2' exist they will be mounted as 280 block disks under slot 5.  And 
as usual the aux memory will be set up as /RAM.
PRODOS is booted by loading the data in the UNIX file 'PRODOS' into memory at 
$2000 and jumping to it with some zero page variables set.  PRODOS UNIX files 
are just a block by block binary dump of the data on the 5.25 disk.  The 
included program will also convert PRODOS disks into UNIX files.

//e Emulation
^^^^^^^^^^^^^
The system will be a 128k //e with an 80col card in slot3 and some combination 
of drives in slots 5, 6 and 7. Apple keys are emulated as well as most of the 
soft switches (see mega2.c)  The VBL bit is emulated as a random number and 
the paddles are NOT currently emulated in the curses version. PR#3 will startup 
80 columns also.  (Note: PRs emulations are actually checks of the PC going to 
Cx000 so the monitor ctrl-p and Cx000g will work to boot an operating system.)
The Apple //e arrow keys must be typed as their control key equivalents (I 
didn't like the idea of timing out ESC sequences).  Thus for a back-arrow you 
would type ctrl-h,  for a forward arrow type ctrl-u, for a down arrow type ctrl-
j and for an up arrow type ctrl-k.  As mentioned earlier, since there is no 
'universal' method for looking at 'meta' keys you must toggle the apple keys on 
and off using a ctrl-d 1/0 sequence.  In the graphics version this is no 
longer necessary as the arrow keys are mapped correctly and mouse buttons map to
the apple keys.

Obtain the needed CDROM and PRODOS files
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
   1) Boot your //e into PRODOS
   2) Get the CDROM file with the following commands:

      .. code::

         ] call -151
         * c007:0
         * 2100<c100.ffffm
         * c006:0
         * bsave cdrom,a$2100,l$3f00

   3) Use you favorite modem program to transfer the files 'cdrom' and 'prodos' as 
      binary data onto the host system.

To convert a 5.25 disk for use under the emulator
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
To convert a 5.25 disk into the proper UNIX file format you need to run the 
following program.  This program works for both DOS 3.3 and PRODOS disks but 
runs under PRODOS.  Note: the file generated by this program is 143360 bytes 
long and will NOT fit on a standard 5.25 disk.  You must select an output path 
onto a device with at least that much free space for this program to work.  One
could rewrite the program to output several smaller files however to bypass this
problem.  Once you have the 143360 byte file you need only transfer the file as
binary data onto the UNIX system and name the file the same as one of the disk 
drive files.  For example: to get Appleworks running you would run the program 
on both sides of the Appleworks disk and upload the files to your UNIX box.  
Then rename the files 's5d1' and 's5d2'.  Boot the emulator into PRODOS and 
Appleworks is at your command from disks in slot 5.  

Since s7d2 is a larger  volume I recommend copying all the necessary Appleworks files 
from the slot 5 disks to that disk using Copy //+ or the Filer and running Appleworks from 
there. Note: this copy procedure is done from within the emulator. It is not a 
UNIX command.

Here is the source to the disk conversion program (again this is PRODOS code):

.. code:: basic
   
   5  LOMEM: 8 * 4096 + 1
   6  GOSUB 3000
   10  HOME
   20  PRINT "PROGRAM TO CONVERT A 5.25 "
   30  PRINT "DISK IN SLOT 6 DRIVE 1 TO"
   40  PRINT "A SINGLE FILE"
   50  PRINT : PRINT "ENTER DESTINATION FILE:";
   60  INPUT A$
   70  FOR BL = 0 TO 34
   75  HTAB 1: VTAB 20: PRINT "LOADING TRK:";BL
   80  FOR B1 = 0 TO 7
   90 ADDR = 8192 + B1 * 512
   100 BK = (BL) * 8 + B1
   110  GOSUB 1000
   120  NEXT
   130  PRINT  CHR$ (4);"BSAVE ";A$;",A$2000,L$1000,B";BL * 4096
   140  NEXT BL
   500  END
   1000  REM
   1010  POKE 768 + 10,ADDR / 256
   1020  POKE 768 + 12,BK / 256: POKE 768 + 11,BK -  PEEK (768 + 12) * 256
   1030  CALL 768
   1040  RETURN
   2000  DATA  32,0,191,128,7,3,96,3,96,0,255,5,4
   3000  FOR I = 768 TO 768 + 12
   3001  READ J: POKE I,J: NEXT
   3005  RETURN


Parting Shots
^^^^^^^^^^^^^
The emulator has been tested with several packages: Appleworks 2.0, Copy II+, 
Merlin Pro, the system master disks...  and seems to work fairly well. 

A few notes/problems I have seen with the program:

- If your linker cannot resolve beep() then it is likely that you
  are building on a SUN/Solburne without the full curses implementation.  I
  have seen people with this problem on machines with the older curses lib
  also.  Anyway the cure is simple:  remove the offending line.  There is
  a line in the file mega2.c reading:
  *if (BeepNoise) beep();*  Simply delete the line and the program will 
  build fine but it will not emulate the speaker.
  A simpler solution is shown in the Makefile.  Add -DNOBEEP to the definition of OPTS.

- A further note:  On some systems which exhibit the beep problem
  it has been found that when entering the debugger the RETURN key generates
  a CR instead of the normal CR LF.  If the debugger appears unresponsive
  to you (i.e. you type a command, press return,  the cursor runs to the left
  but the debugger fails to recognize the fact) use ctrl-j to send a LF
  directly which will send the line to the debugger.  So under some systems
  (especially those with older curses libraries) when entering debugger
  commands you must use ctrl-j instead of RETURN to end lines.  Try
  RETURN first and if it does not work try ctrl-j.

- Two further enhancements: a clock and unix file access.

  - First is support for a ProDOS clock.  Basically any read to locations $c0fd
    while the system is in ProDOS emulation mode will cause the emulator to
    read the time/date from the host system and place it into the ProDOS globals.
    There is a program named: CONN.CLOCK on the boot disk which sets the ProDOS
    system env flag to tell it there is a clock in the system and it patches the
    clock JMP vector to jump to $c0fd which forces a read of the location and
    thus reads the clock (admittedly a bit of a kludge but it works).  If your
    compiler punts on the calls to get the time from your system, see the Makefile
    for a flag to disable the clock code.

  - Second is an interface via $300 to UNIX system.  This allows a program
    running under the emulator to read/write blocks of memory to the host
    filesystem.  It would be very easy to write a program to read and write
    files between the emulator and the host file system using this interface.
    Unfortunately at this time the interface is largely untested and the
    program which runs in the emulator has not been written yet.

    To use: setup parameter block at $300 in the emulator and call $c0fe 
    Disk I/O parameter block:

    .. code::

      $300 = 0 for read 1 for write
      $301-$303 = host file address  (where in host file to R/W)
      $304-$305 = memory buffer address  (where in memory to R/W)
      $306-$307 = length of I/O request  (how big is the block)
      $310-?    = zero terminated UNIX filename  (host filename)


    The host file address is 24 bits long while the memory address and the block
    length are limited to 16 bits.  One further note: all memory accessed via this
    interface MUST reside in the main memory bank (main 64K) and must be RAM
    (i.e. you cannot write out an image of the ROMs) since this routine does NOT
    use the MegaGet/PutMem routines.


    Note: Locations $c0fe and $c0fd return the value $60 (RTS) so it is
    safe to JMP to them.  See the file extras.c for details on both of these
    extensions.


- Other changes in this version include a rewrite of the Mega*Mem calls
  into a state machine format (faster on some boxes) and a patch to make 
  inverse lowercase text look reasonable.


Graphics version specific stuff
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
This information is specific to the graphics version of the
Apple //e simulator.

The graphical version of the simulator has all the features of the
curses version with the following additions:

1) Black and white HIRES graphics with support for page flipping

2) Color LORES graphics (page 1 only)

3) Joystick emulation.  The position of the mouse pointer
   within the emulation window is proportional to the
   current position of the joystick.  The left mouse
   button can be used to quickly center the joystick.
   Joystick buttons are also emulated via the left and
   center mouse buttons and by the F1 and F2 function
   keys.

4) Mousetext emulation.  The files pri.font and alt.font
   describe the fonts used in the emulator in a simple
   user-editable format.

5) Arrow key emulation.  The arrow keys now work properly.

6) Access to the debugger.  The old debugger still exists in
   this version of the simulator.  To access it you
   press the F3 key.  You may then interact with the
   debugger through the text port of the shell used to
   launch the program.

.. note::

   As with all proper GL programs the emulator will only take input
	when the mouse is in the emulator window.  To exit the emulator
	select the window quit option from the window popup or quit from
	the debugger (ie F3 then q). 


Performance Note
^^^^^^^^^^^^^^^^

Graphics emulation is performed by buffering all writes to video
memory into graphics buffers.  The screen is updated periodically
via rectwrite calls from those buffers.  This update is triggered
via the TIMER0 pseudo device.  The rate of update is controlled
via a noise(TIMER0,x) call.  I have reduced this update rate so 
that the program runs ok on 4D20 Personal Irises.  On faster
machines the value of x can be reduced down to 1/2 second or less
(on or 4D120GTX it can be as high as 1/5 second).  If the emulator
starts to come up when the update rate is too high it can fill the
queue with unhandled TIMER events (ie some machines just can't
bit blast fast enough).  If the simulator seems to come up and
hang after opening a window (although ps reports the program is
burning up CPU time) try increasing the value of x in the 
noise(TIMER0,x) call.  This should not be necessary as I set the
value on one of the slower GL bit blasting machine.  I
do have a couple of ideas on how to improve this but this design
is all I have time for right now :).


TODO
----

- Rework the SDL implementation to use threads
- Add color and perhaps DHGR support to SDL version
- Add more key support (e.g. oa, ca, quit, etc) SDL and maybe ncurses
- Commit to the SCONS build system
- Support standard .dsk/.do and .po format files


License
-------
`apple-two-emu` is licensed under the MIT license.

