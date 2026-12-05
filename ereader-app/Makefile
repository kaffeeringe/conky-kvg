# Cross-build of the KVG departures app for PocketBook eReaders (ARM).
#
#   make                build kvg-ereader.app
#   make install DEST=/run/media/$USER/Pocket622   copy to mounted reader
#   make clean
#
# Toolchain: Debian/Ubuntu arm-linux-gnueabi-gcc with static libc (device fw 4.x
# glibc is older than the host cross-glibc). PB_SDK = SDK_481 sysroot usr/local.

CROSS_COMPILE ?= arm-linux-gnueabi-
CC      := $(CROSS_COMPILE)gcc

PB_SDK  ?= $(HOME)/pocketbook-sdk/SDK_481/arm-obreey-linux-gnueabi/sysroot/usr/local

CFLAGS  ?= -O2 -Wall -Wextra -I$(PB_SDK)/include -I$(PB_SDK)/include/freetype2 -I$(PB_SDK)/../include -I$(PB_SDK)/../include/freetype2
LDFLAGS ?= -L$(PB_SDK)/lib -Wl,--allow-shlib-undefined
LDLIBS  ?= -linkview -static-libgcc -Wl,-Bstatic -lc -Wl,-Bdynamic $(PB_SDK)/../lib/libfreetype.so $(PB_SDK)/../lib/libz.so -lm

APP := kvg-ereader.app
SRC := src/main.c src/kvg_json.c
HDR := src/kvg_json.h

all: $(APP)

$(APP): $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC) $(LDFLAGS) $(LDLIBS)

install: $(APP)
	cp $(APP) "$(DEST)/applications/kvg-ereader.bin"
	printf '#!/bin/sh\necho wrapper-start >> /mnt/ext1/kvg.err\nLD_DEBUG=libs LD_BIND_NOW=1 /mnt/ext1/applications/kvg-ereader.bin 2>>/mnt/ext1/kvg.err\necho "exit=$$?" >> /mnt/ext1/kvg.err\n' > "$(DEST)/applications/$(APP)"

clean:
	rm -f $(APP)

.PHONY: all install clean
