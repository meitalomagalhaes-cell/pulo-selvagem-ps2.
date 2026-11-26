# Compilar com ps2sdk (veja README.md).  Ex.: docker run --rm -v "$PWD":/src -w /src ps2dev/ps2dev make
EE_BIN = PULO.ELF
EE_OBJS = src/main_ps2.o src/be_ps2.o src/game.o src/gfx.o src/font.o src/scene.o
EE_INCS += -I$(PS2DEV)/gsKit/include -Isrc
EE_LDFLAGS += -L$(PS2DEV)/gsKit/lib
EE_LIBS = -lgskit -ldmakit -lpad -lm -lc -lkernel
EE_CFLAGS += -O2 -G0 -Wall -DPS2

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
