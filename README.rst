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

This is by no means a complete emulator.  It does not emulate sound,
exact timing and only emulate disk drives by intercepting block level I/O
(e.g. RWTS and ProDOS drivers).  It is more of an interesting toy.


Details
-------

This software package is an Apple //e emulator.  Emulation includes the 65C02 
and an extended 80 column video card.  Dos 3.3 and ProDOS are supported.  The 
emulator uses the curses package for display.


Building the Application
^^^^^^^^^^^^^^^^^^^^^^^^

The source code for the program is provided in this repo.  It uses the
scons build system and thus an installed Python interpreter.  A virtual
python environment is strongly suggested.

Clone the repo and build it completely with:

.. code:: bash

   python -m virtualenv venv
   source venv/bin/activate
   python -m pip install scons
   scons
   cd bin
   ./apple2eg


On most systems make should run ok. 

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
- f : Change disk images for various drives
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
files **s5d1.po** and/or **s5d2.po** are in the directory they can be accessed 
under DOS 3.3 as slot 5 drives 1 and 2.

DOS 3.3 is booted by loading BOOT2 into memory (for the curious this is done by 
loading sectors in the memory range $b600-$bfff starting from track 0 sector 0 
and then jumping into BOOT2.  See Beneath Apple DOS for further discussion.) 
from the UNIX file and executing it.  Some non-standard DOS 3.3s may also be 
run (read some non-standard games which still use the $bd00 RWTS).  

The emulator intercepts RWTS execution at $bd00 and does not actually emulate 
drive hardware.  Note the DOS 3.3 "master" disks that perform BOOT2 relocation
for memory sizes less than 48k can not be booted by this emulator.

The emulator supports both DOS 33 (.do and .dsk disk images) and ProDOS (.po)
sector orders.  It uses the filename extension to make this decision.  If the 
image filename ends in '.po' the ProDOS block sector order is used, in all 
other cases, the DOS 3.3 incremental sector order is used.


ProDOS Emulation
^^^^^^^^^^^^^^^^

Under ProDOS there are two or four drives.  Slot 6 drive 1 is a 280 block boot 
volume.  Slot 6 drive 2 is a 1024 block quasi-hard drive. If the files 's5d1' 
and/or 's5d2' exist they will be mounted as 280 block disks under slot 5.  And 
as usual the aux memory will be set up as /RAM.

PRODOS is booted by loading the data in the UNIX file 'PRODOS' into memory at 
$2000 and jumping to it with some zero page variables set.  PRODOS UNIX files 
are just a block by block binary dump of the data on the 5.25 disk. 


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


Additional Notes/Issues
^^^^^^^^^^^^^^^^^^^^^^^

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


Extension: ProDOS Clock
"""""""""""""""""""""""

A ProDOS clock is emulated.  Basically any read to locations $c0fd
while the system is in ProDOS emulation mode will cause the emulator to
read the time/date from the host system and place it into the ProDOS globals.
There is a program named: CONN.CLOCK on the boot disk which sets the ProDOS
system env flag to tell it there is a clock in the system and it patches the
clock JMP vector to jump to $c0fd which forces a read of the location and
thus reads the clock (admittedly a bit of a kludge but it works).  If your
compiler punts on the calls to get the time from your system, see the Makefile
for a flag to disable the clock code.


Extension: Host Filesystem Access
"""""""""""""""""""""""""""""""""

There is an interface via control block at $300 to UNIX system.  This allows a 
program running under the emulator to read/write blocks of memory to the host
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


Graphics version specific stuff
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

This information is specific to the graphics version of the
Apple //e simulator.  In particular, the SDL implementation 
as the IrisGL version has been deprecated.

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


Performance Note
""""""""""""""""

Graphics emulation is performed by buffering all writes to video
memory into graphics buffers.  The screen is updated periodically
via pixel blit calls from those buffers.  This update is triggered
via timing.  The rate of update is controlled
via the SDL event loop (every REFRESH_INTERVAL_MS milliseconds). 
In the long run, the update needs to be moved into a thread, but
that work would only be done if the CPU execution were made cycle
accurate (same work needed to support proper audio)/


TODO
----

- Rework the SDL implementation to use threads, cycle accurate timing, sound
- Add color and perhaps DHGR support to SDL version
- Boot ProDOS from the PRODOS file inside of the disk image

License
-------

`apple-two-emu` is licensed under the MIT license.

