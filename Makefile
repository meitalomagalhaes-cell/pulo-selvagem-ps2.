EE_BIN = PULO.ELF
EE_OBJS = main_ps2.o be_ps2.o game.o gfx.o font.o scene.o
EE_INCS += -I$(PS2DEV)/gsKit/include -I.
EE_LDFLAGS += -L$(PS2DEV)/gsKit/lib
EE_LIBS = -lgskit -ldmakit -lpad -lm -lc -lkernel
EE_CFLAGS += -O2 -G0 -Wall -DPS2

all: $(EE_BIN)

clean:
	rm -f $(EE_BIN) $(EE_OBJS)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
