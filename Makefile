#---------------------------------------------------------------------------------
# TREVOR PET PSP - 민트 '트래버(ㅌ)' 다락방 다마고치 (Sony PSP homebrew)
#
# Standard PSPSDK Makefile (pspdev toolchain). The GitHub Actions workflow
# builds it inside the pspdev/pspdev Docker image and packs EBOOT.PBP with
# ICON0.PNG (144x80) and PIC1.PNG (480x272) for the PSP XMB menu.
#---------------------------------------------------------------------------------
TARGET   := trevor-pet-psp
OBJS     := source/main_psp.o source/game.o source/gfx.o

CFLAGS   := -O2 -G0 -std=gnu17 -Wall -Wextra -DTREVOR_PSP_PORT
CXXFLAGS := $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS  := $(CFLAGS)

LIBDIR   :=
LIBS     := -lpspaudio
LDFLAGS  :=

# Build a PRX and wrap it into an EBOOT.PBP
BUILD_PRX       = 1
EXTRA_TARGETS   = EBOOT.PBP
PSP_EBOOT_TITLE = TREVOR PET PSP
PSP_EBOOT_ICON  = ICON0.PNG
PSP_EBOOT_PIC1  = PIC1.PNG

PSPSDK := $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
