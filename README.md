# ⚔️🤖 StarWars Rebellion Fighter 🌌⚔️

A 2D space shooter written in C with SDL2: fly a rebel fighter, shoot down waves of imperial fighters and survive as long as you can.

![Screenshots: opening crawl, main menu, gameplay](RebellionFighter/docs/screenshots.png)

## Features

- Opening story crawl drawn in perspective (`SDL_RenderGeometry`)
- Main menu, pause, game over screen and a saved high score
- Smooth ship movement with acceleration and a fake 3D roll when strafing
- Glowing lasers, particle explosions with sparks and smoke, engine trails
- Screen shake, hit flashes, red damage flash
- Parallax starfield over a scrolling nebula background
- Three enemy types (diver, weaver, gunner) and endless waves that get harder
- Fixed-timestep game loop: the game runs the same at 60 Hz and 144 Hz
- Resizable window and fullscreen; the picture scales from 1280×720

## Controls

| Key | Action |
| --- | --- |
| Arrows / WASD | Fly |
| Space (or J) | Fire |
| Esc / P | Pause |
| Enter | Select in menus |
| F1 | Show FPS |
| F11 | Fullscreen |

## Building

You need a C compiler and the development packages of **SDL2**, **SDL2_image** and **SDL2_ttf**.

### Linux

```sh
# Debian / Ubuntu
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev
# Fedora: sudo dnf install gcc make pkgconf SDL2-devel SDL2_image-devel SDL2_ttf-devel
# Arch:   sudo pacman -S base-devel sdl2 sdl2_image sdl2_ttf

cd RebellionFighter
make run
```

### macOS

Install [Homebrew](https://brew.sh/) and the Xcode command line tools (`xcode-select --install`), then from the repository root:

```sh
brew install pkg-config sdl2 sdl2_image sdl2_ttf
cd RebellionFighter
make run
```

`pkg-config` is recommended. Without it the Makefile falls back to `sdl2-config`, then to the Homebrew prefix (`/opt/homebrew` on Apple Silicon, `/usr/local` on Intel).
If you see `'SDL2/SDL_image.h' file not found`, run `brew install pkg-config sdl2_image sdl2_ttf` and try `make clean run` again.

### Windows

With [MSYS2](https://www.msys2.org/) (UCRT64 shell):

```sh
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf make \
          mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-SDL2_image mingw-w64-ucrt-x86_64-SDL2_ttf
cd RebellionFighter
make run
```

Or with Visual Studio and [vcpkg](https://vcpkg.io/):

```sh
vcpkg install sdl2 sdl2-image sdl2-ttf
cmake -S RebellionFighter -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

CMake works on every platform too and copies `assets/` next to the executable.

## Code structure

```
RebellionFighter/
├── src/
│   ├── main.c        window, main loop, state switching, high score file
│   ├── app.h         shared App struct and game states
│   ├── input.c       keyboard state (held / just pressed)
│   ├── assets.c      textures, fonts, generated glow sprite
│   ├── text.c        text drawing, neon glow text
│   ├── screens.c     intro crawl, menu, pause, game over
│   ├── game.c        gameplay: waves, collisions, score, HUD, camera shake
│   ├── player.c      player ship
│   ├── enemies.c     enemy types and their behaviour
│   ├── bullets.c     lasers
│   ├── particles.c   explosions, sparks, engine trails
│   └── starfield.c   parallax background
├── assets/           images and fonts (sprites/ holds the in-game ships)
├── Makefile
└── CMakeLists.txt
```

## Roadmap

- Sound effects and music (SDL2_mixer)
- Sprite-sheet animations for explosions and ships
- Power-ups (shield, double laser), boss fights, levels with different backgrounds
- Gamepad support

## Legal

This is a non-commercial fan project. Star Wars and related names are trademarks of Lucasfilm Ltd. / Disney; this project is not affiliated with them. Replace the ship images with your own art before publishing the game anywhere.
