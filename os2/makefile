# Makefile for the OS/2 port of GNU Midnight Commander (Open Watcom wmake)
#
#   wmake -h            text mode (mc.exe) and Presentation Manager (mcpm.exe)
#   wmake -h mc.exe     only the text mode program
#   wmake -h TARGET=nt  test program for Windows, see tests/
#   wmake -h clean
#
# WATCOM has to be set, and its directory for the host be in the PATH.
# Run it in this directory.

!ifndef TARGET
TARGET = os2
!endif

O   = obj\$(TARGET)
CC  = wcc386
INC = -iinclude -i.. -isrc -iglib -i$(%WATCOM)\h -i$(%WATCOM)\h\$(TARGET)
# -bm: multithread run-time library
# -s -sg: no overflow checks, but large frames grow the stack page by page, and the stack is moved
#   away from a 64 KB boundary before 16-bit code (VIO, KBD, MOU) is called
# -ei: enums are int   -zp4 is what the system expects
CFLAGS = -zq -za99 -bt=$(TARGET) -bm -5r -ot -zp4 -ei -s -sg -w2 -wcd=136 -wcd=202 $(INC)

GLIB = $(O)\core.obj $(O)\unicode.obj $(O)\tables.obj $(O)\regex.obj $(O)\keyfile.obj &
       $(O)\option.obj $(O)\fileutil.obj
PORT = $(O)\posix.obj $(O)\sys_$(TARGET).obj $(O)\tty-os2.obj $(O)\con_keys.obj &
       $(O)\linediff.obj

!include objs.mk

!ifeq TARGET os2
all: mc.exe mcpm.exe .SYMBOLIC
!else
all: mctest.exe .SYMBOLIC
!endif

COMMON = $(GLIB) $(PORT) $(MCOBJS)

mc.exe: $(COMMON) $(O)\main.obj $(O)\con_vio.obj $(O)\mc.lnk src\mc.lnk
	wlink op q @src\mc.lnk name $@ @$(O)\mc.lnk

mcpm.exe: $(COMMON) $(O)\main_pm.obj $(O)\con_pm.obj $(O)\mcpm.res $(O)\mcpm.lnk src\mcpm.lnk
	wlink op q @src\mcpm.lnk name $@ @$(O)\mcpm.lnk
	wrc -q -bt=os2 $(O)\mcpm.res $@

mctest.exe: $(COMMON) $(O)\main.obj $(O)\con_test.obj $(O)\mctest.lnk
	wlink op q sys nt op stack=2m name $@ @$(O)\mctest.lnk

$(O)\mc.lnk: makefile objs.mk
	@%create $^@
	@for %i in ($(COMMON) $(O)\main.obj $(O)\con_vio.obj) do @%append $^@ file %i

$(O)\mcpm.lnk: makefile objs.mk
	@%create $^@
	@for %i in ($(COMMON) $(O)\main_pm.obj $(O)\con_pm.obj) do @%append $^@ file %i

$(O)\mctest.lnk: makefile objs.mk
	@%create $^@
	@for %i in ($(COMMON) $(O)\main.obj $(O)\con_test.obj) do @%append $^@ file %i

$(O)\mcpm.res: src\mcpm.rc src\mcpm.ico src\mcpm.h
	wrc -q -r -bt=os2 -isrc -i$(%WATCOM)\h\os2 -fo=$@ src\mcpm.rc

.c: src;glib
.c{$(O)}.obj: .AUTODEPEND
	$(CC) $(CFLAGS) -fo=$@ $<

!include rules.mk

.BEFORE
	@if not exist obj mkdir obj
	@if not exist $(O) mkdir $(O)

clean: .SYMBOLIC
	-rm -f $(O)\*.obj $(O)\*.lnk $(O)\*.res *.exe *.map *.err
