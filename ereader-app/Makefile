# Cross-build of the KVG departures app for PocketBook eReaders (ARM).
#
# Prereqs: PocketBook SDK toolchain, e.g.
#   arm-obreey-linux-gnueabi-gcc  (SDK_481)  or  arm-linux-gnueabi-gcc (SDK-B288)
# Point PB_SDK at the SDK sysroot's /usr/local (contains include/ and lib/).
#
#   make                build kvg-ereader.app
#   make install DEST=/run/media/$USER/PB622   copy to mounted reader
#   make clean

CROSS_COMPILE ?= arm-obreey-linux-gnueabi-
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
	printf '#!/bin/sh\nexec /mnt/ext1/applications/kvg-ereader.bin\n' > "$(DEST)/applications/$(APP)"

clean:
	rm -f $(APP)

.PHONY: all install clean
