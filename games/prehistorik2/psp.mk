TARGET = prehistorik2
PSP_EBOOT_TITLE = Prehistorik 2
BUILD_PRX = 1
PSP_LARGE_MEMORY = 0
EXTRA_TARGETS = EBOOT.PBP

VPATH = $(BLUES_ROOT) $(BLUES_ROOT)/p2
INCDIR = $(BLUES_ROOT) $(BLUES_ROOT)/p2 $(NATIVE_ROOT)/games/prehistorik2
OBJS = psp_main.o sys_psp.o mixer.o util.o bosses.o game.o level.o monsters.o \
       resource.o screen.o sound.o staticres.o unpack.o
CFLAGS = -O2 -G0 -std=gnu11 -DPSP -fwrapv
LIBS = -lpspgu -lpspge -lpspaudio -lmodplug -lstdc++ -lm

PSPSDK := $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

psp_main.o: $(NATIVE_ROOT)/games/prehistorik2/psp_main.c
	$(CC) $(CFLAGS) -c $< -o $@
