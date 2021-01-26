TARGET = Chrome_Dinosaur
OBJS = main.o graphics.o framebuffer.o
INCDIR =
CFLAGS = -O3 -G0 -Wall -mgp32  -mlong32 -g
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)
LIBDIR =
LDFLAGS =
LIBS= -lpspgum -lpsppower -lpspgu -lpng -lz -lm -lstdc++
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Chrome_Dinosaur
PSP_EBOOT_ICON = ICON0.png
PSP_EBOOT_ICON1 = NULL
PSP_EBOOT_UNKPNG = ICON.png

PSP_EBOOT_SFO = PARAM.SFO
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak