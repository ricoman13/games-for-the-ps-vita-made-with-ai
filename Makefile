TARGET = DinoScape
CC = arm-vita-eabi-gcc
CFLAGS = -Wl,-q -Wall -Wno-incompatible-pointer-types -O2 -std=c99 -Iinclude
LIBS = -lvitaGL -lvitashark -lSceShaccCg_stub -lSceShaccCgExt -ltaihen_stub -lSceDisplay_stub -lSceGxm_stub -lSceSysmodule_stub -lSceCtrl_stub -lSceTouch_stub -lSceAudio_stub -lSceFiber_stub -lSceKernelDmacMgr_stub -lSceAppMgr_stub -lSceCommonDialog_stub -lmathneon -lstdc++ -lm -lc
OBJS = src/collision.o src/dino.o src/input.o src/main.o src/mesh.o src/player.o src/render.o src/shacc_stub.o src/texture.o src/world.o

all: $(TARGET).vpk

src/collision.o: src/collision.c
	$(CC) $(CFLAGS) -c -o src/collision.o src/collision.c
src/dino.o: src/dino.c
	$(CC) $(CFLAGS) -c -o src/dino.o src/dino.c
src/input.o: src/input.c
	$(CC) $(CFLAGS) -c -o src/input.o src/input.c
src/main.o: src/main.c
	$(CC) $(CFLAGS) -c -o src/main.o src/main.c
src/mesh.o: src/mesh.c
	$(CC) $(CFLAGS) -c -o src/mesh.o src/mesh.c
src/player.o: src/player.c
	$(CC) $(CFLAGS) -c -o src/player.o src/player.c
src/render.o: src/render.c
	$(CC) $(CFLAGS) -c -o src/render.o src/render.c
src/shacc_stub.o: src/shacc_stub.c
	$(CC) $(CFLAGS) -c -o src/shacc_stub.o src/shacc_stub.c
src/texture.o: src/texture.c
	$(CC) $(CFLAGS) -c -o src/texture.o src/texture.c
src/world.o: src/world.c
	$(CC) $(CFLAGS) -c -o src/world.o src/world.c

eboot.elf: $(OBJS)
	$(CC) $(CFLAGS) -o eboot.elf $(OBJS) $(LIBS)

$(TARGET).velf: eboot.elf
	vita-elf-create eboot.elf $(TARGET).velf

eboot.bin: $(TARGET).velf
	vita-make-fself $(TARGET).velf eboot.bin

param.sfo:
	vita-mksfoex -s TITLE_ID="DINO00001" "DinoScape" param.sfo

$(TARGET).vpk: eboot.bin param.sfo
	vita-pack-vpk -s param.sfo -b eboot.bin -a assets/textures/ground.raw=assets/textures/ground.raw -a assets/textures/dino.raw=assets/textures/dino.raw -a assets/textures/weapon.raw=assets/textures/weapon.raw -a assets/textures/hud.raw=assets/textures/hud.raw $(TARGET).vpk

clean:
	rm -f $(OBJS) eboot.elf $(TARGET).velf eboot.bin param.sfo $(TARGET).vpk

.PHONY: all clean
