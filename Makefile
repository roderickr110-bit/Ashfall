include $(DEVKITARM)/3ds_rules
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := -g -O2 -Wall -mword-relocations -ffunction-sections $(ARCH) -D__3DS__ -I$(CTRULIB)/include
LIBS := -L$(CTRULIB)/lib -lcitro2d -lcitro3d -lctru -lm

ashfall.3dsx: ashfall.elf

ashfall.elf: main.c
	$(CC) $(CFLAGS) -specs=3dsx.specs $(ARCH) main.c $(LIBS) -o $@
