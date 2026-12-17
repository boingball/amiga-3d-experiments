CROSS_CC ?= m68k-amigaos-gcc
CFLAGS ?= -O2 -m68020-60 -Wall -Wextra
.PHONY: all
all: build/ChristmasTree build/SpinningCube
build/ChristmasTree: src/xmastree.c
	mkdir -p build
	$(CROSS_CC) $(CFLAGS) -noixemul -s -o $@ $<
build/SpinningCube: src/spinning-cube.c
	mkdir -p build
	$(CROSS_CC) $(CFLAGS) -noixemul -s -o $@ $<
