# Rebellion Fighter - simple Makefile (Linux / macOS / MSYS2).
# Needs SDL2, SDL2_image, SDL2_ttf and SDL2_mixer development packages.
# Uses pkg-config when available, otherwise sdl2-config or Homebrew/usr paths.
#
#   make            build ./rebellion-fighter
#   make run        build and start the game
#   make debug      build with AddressSanitizer
#   make clean

CC      ?= gcc
TARGET  := rebellion-fighter
SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:src/%.c=build/%.o)

CFLAGS  += -std=c99 -Wall -Wextra -O2
LDLIBS  += -lm

# Find SDL2: pkg-config first, then sdl2-config, then common install prefixes
# (Homebrew on Apple Silicon / Intel, /usr/local, /usr).
PKGS    := sdl2 SDL2_image SDL2_ttf SDL2_mixer
SDL_LIBS_EXTRA := -lSDL2_image -lSDL2_ttf -lSDL2_mixer

ifneq ($(shell pkg-config --exists $(PKGS) 2>/dev/null && echo yes),)
  CFLAGS += $(shell pkg-config --cflags $(PKGS))
  LDLIBS := $(shell pkg-config --libs $(PKGS)) $(LDLIBS)
else ifneq ($(shell command -v sdl2-config 2>/dev/null),)
  # sdl2-config points at include/SDL2; the code includes <SDL2/...>, so add include/ too.
  SDL_PREFIX := $(shell sdl2-config --prefix)
  CFLAGS += $(shell sdl2-config --cflags) -I$(SDL_PREFIX)/include
  LDLIBS := $(shell sdl2-config --libs) $(SDL_LIBS_EXTRA) $(LDLIBS)
else
  SDL_PREFIX := $(firstword $(foreach p,$(shell brew --prefix 2>/dev/null) /opt/homebrew /usr/local /usr,\
                  $(if $(wildcard $(p)/include/SDL2/SDL_image.h),$(p))))
  ifeq ($(SDL_PREFIX),)
    $(error SDL2 not found. Install SDL2, SDL2_image, SDL2_ttf, SDL2_mixer (and pkg-config); see README.md)
  endif
  CFLAGS += -I$(SDL_PREFIX)/include -I$(SDL_PREFIX)/include/SDL2 -D_THREAD_SAFE
  LDLIBS := -L$(SDL_PREFIX)/lib -lSDL2 $(SDL_LIBS_EXTRA) $(LDLIBS)
endif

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

# Checks that don't need a window, e.g. the gamepad mapping.
test: build/test_gamepad
	SDL_VIDEODRIVER=dummy ./build/test_gamepad

build/test_gamepad: tests/test_gamepad.c build/input.o | build
	$(CC) $(CFLAGS) -Isrc -o $@ $^ $(LDFLAGS) $(LDLIBS)

clean:
	rm -rf build $(TARGET)

.PHONY: all run debug clean test
