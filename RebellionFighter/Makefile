# Rebellion Fighter - simple Makefile (Linux / macOS / MSYS2).
# Needs SDL2, SDL2_image and SDL2_ttf development packages and pkg-config.
#
#   make            build ./rebellion-fighter
#   make run        build and start the game
#   make debug      build with AddressSanitizer
#   make clean

CC      ?= gcc
TARGET  := rebellion-fighter
SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:src/%.c=build/%.o)

PKGS    := sdl2 SDL2_image SDL2_ttf
CFLAGS  += -std=c99 -Wall -Wextra -O2 $(shell pkg-config --cflags $(PKGS))
LDLIBS  += $(shell pkg-config --libs $(PKGS)) -lm

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.c $(wildcard src/*.h) | build
	$(CC) $(CFLAGS) -c -o $@ $<

build:
	mkdir -p build

run: $(TARGET)
	./$(TARGET)

debug: CFLAGS += -g -O0 -fsanitize=address,undefined
debug: LDFLAGS += -fsanitize=address,undefined
debug: clean $(TARGET)

clean:
	rm -rf build $(TARGET)

.PHONY: all run debug clean
