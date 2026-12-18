# ⚔️🤖 StarWars Rebellion Fighter 🌌⚔️

A 2D space shooter written in C with SDL2: fly a rebel fighter, shoot down waves of imperial fighters and survive as long as you can.

![Screenshots: war selection, Clone Wars and Empire eras](RebellionFighter/docs/screenshots.png)

![Screenshots: bosses and power-ups](RebellionFighter/docs/screenshots_bosses.png)

![Screenshots: Old Republic era](RebellionFighter/docs/screenshots_old_republic.png)

![Screenshots: pilot selection and special abilities](RebellionFighter/docs/screenshots_pilots.png)

![Screenshots: the ending after the last boss](RebellionFighter/docs/screenshots_victory.png)

![Screenshot: the hangar between planets](RebellionFighter/docs/screenshot_hangar.png)

![Screenshots: ground runs](RebellionFighter/docs/screenshots_ground.png)

## Features

- Three wars to choose from: **The Clone Wars** (Republic starfighter vs. droid armada), **Age of the Empire** (rebel fighter vs. imperial squadrons) and **The Old Republic** (Jedi starfighter vs. Sith fleet), each with its own ships, laser colours, music and boss
- Nine original pilots, three per war, each with a portrait, their own speed, firepower and hull, and a special ability on Shift: homing missile volley, Force push shockwave, overdrive (triple fire rate), Force focus (enemies slow down) or two wingmen that fly with you
- A full campaign per war: three planets, nine waves and a boss on every planet. Destroy the last capital ship to win and see the ending: the fleet celebrates with fireworks, jumps home in formation, an epilogue crawl tells what happened next and your pilot gets a medal (with its own victory march)
- Ground runs: the middle wave of every planet drops the squadron to the surface on speeder bikes, over dunes, ice fields, lava, jungle canopy, crystal plains and more, with enemy speeders, gun turrets and rocks to steer around
- Two-player co-op on one computer: each player picks a pilot, shares score, credits and upgrades; a pilot who is shot down rejoins at the next planet
- Survival mode: endless waves across every location with no shop and ever tougher enemies; the best ten runs go on a records table with your initials
- A hangar between planets: spend credits earned from kills and bosses on rapid fire, laser power, a shield generator, hull plating, engines, a faster ability recharge or hull repair (three levels each, kept in the save)
- Autosave at the start of every planet: **Continue** in the main menu picks up where you left off, and after a game over Enter retries from the current planet. Won wars are marked on the war selection screen
- A capital-ship boss at the end of every planet (droid carrier, imperial dreadnought, Sith warship) with three attack phases, escorts and a chain-explosion death
- Power-ups dropped by enemies: shield (absorbs 3 hits), triple laser, hull repair
- Three locations per war (desert, ocean and lava worlds; ice planet, ringed gas giant, imperial moon; jungle temple world, crystal world, Sith tomb world) with hyperspace jumps between them every three waves
- Opening story crawl drawn in perspective (`SDL_RenderGeometry`)
- Main menu, pause, game over screen and a saved high score
- Smooth ship movement with acceleration and a fake 3D roll when strafing
- Glowing lasers, particle explosions with sparks and smoke, engine trails
- Screen shake, hit flashes, red damage flash
- Parallax starfield over a scrolling nebula background
- Five enemy types that all shoot back (diver, weaver, interceptor, gunner, bomber) and endless waves that get harder
- Original orchestral-style soundtrack, sound effects and radio voice lines, all synthesized by `tools/gen_audio.py`
- Fixed-timestep game loop: the game runs the same at 60 Hz and 144 Hz
- Resizable window and fullscreen; the picture scales from 1280×720

## Controls

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Fly | Arrows / WASD | Left stick / D-pad |
| Fire | Space (or J) | A / right trigger |
| Pilot's special ability | Shift (or K / E) | X / Y / LB / RB |
| Select in menus | Enter | A |
| Back in menus | Esc | B |
| Pause | Esc / P | Start |
| Sound on/off | M | |
| Show FPS | F1 | |
| Fullscreen | F11 | |

In **co-op** player 1 flies with WASD, fires with Space and uses the ability with Left Shift; player 2 uses the arrows, Right Ctrl or Enter (or Numpad 0) to fire and Right Shift to use the ability. With two gamepads each player gets one; with one gamepad it goes to player 2 and player 1 keeps the keyboard.

Any controller SDL knows (Xbox, PlayStation, Switch Pro and most others) works, including plugging it in while the game runs. It rumbles when you take a hit and when a capital ship goes down. `make test` checks the gamepad mapping with a virtual controller.

## Download

Ready-to-play builds are on the [Releases page](https://github.com/Maksikos-ctrl/RebellionFighterStarWarsCZSK/releases): no compiler or SDL install needed.

| System | File | How to start |
|---|---|---|
| Windows 10/11 | `RebellionFighter-Windows.zip` | Unzip and run `RebellionFighter.exe`. If SmartScreen warns, click *More info* → *Run anyway*. |
| macOS 15+, Apple Silicon (M1 and later) | `RebellionFighter-macOS-AppleSilicon.zip` | Unzip and move *Rebellion Fighter* to Applications. The first time, right-click it → *Open* → *Open* (the app isn't notarized). |
| macOS 15+, Intel | `RebellionFighter-macOS-Intel.zip` | Same as above. |
| Linux | `RebellionFighter-Linux.tar.gz` | Install the SDL2 runtime (`sudo apt install libsdl2-2.0-0 libsdl2-image-2.0-0 libsdl2-ttf-2.0-0 libsdl2-mixer-2.0-0`), unpack and run `./rebellion-fighter`. |

If macOS says the app "is damaged", run `xattr -cr "/Applications/Rebellion Fighter.app"` once in Terminal.

The builds are made by GitHub Actions (`.github/workflows/build.yml`). Every push builds them (Actions tab → the run → *Artifacts*). To publish a release, push a version tag:

```sh
git tag v1.0
git push origin v1.0
```

## Building

You need a C compiler and the development packages of **SDL2**, **SDL2_image**, **SDL2_ttf** and **SDL2_mixer**.

### Linux

```sh
# Debian / Ubuntu
sudo apt install build-essential pkg-config libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev
# Fedora: sudo dnf install gcc make pkgconf SDL2-devel SDL2_image-devel SDL2_ttf-devel SDL2_mixer-devel
# Arch:   sudo pacman -S base-devel sdl2 sdl2_image sdl2_ttf sdl2_mixer

cd RebellionFighter
make run
```

### macOS

Install [Homebrew](https://brew.sh/) and the Xcode command line tools (`xcode-select --install`), then from the repository root:

```sh
brew install pkg-config sdl2 sdl2_image sdl2_ttf sdl2_mixer
cd RebellionFighter
make run
```

`pkg-config` is recommended. Without it the Makefile falls back to `sdl2-config`, then to the Homebrew prefix (`/opt/homebrew` on Apple Silicon, `/usr/local` on Intel).
If you see `'SDL2/SDL_image.h' file not found`, run `brew install pkg-config sdl2_image sdl2_ttf sdl2_mixer` and try `make clean run` again.

### Windows

With [MSYS2](https://www.msys2.org/) (UCRT64 shell):

```sh
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pkgconf make \
          mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-SDL2_image mingw-w64-ucrt-x86_64-SDL2_ttf mingw-w64-ucrt-x86_64-SDL2_mixer
cd RebellionFighter
make run
```

Or with Visual Studio and [vcpkg](https://vcpkg.io/):

```sh
vcpkg install sdl2 sdl2-image sdl2-ttf "sdl2-mixer[libvorbis]"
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
│   ├── audio.c       music, sound effects, radio voice lines (SDL2_mixer)
│   ├── text.c        text drawing, neon glow text
│   ├── screens.c     intro crawl, menu, war and pilot selection, pause, game over
│   ├── era.c         the three wars: sides, ships, lasers, music, bosses, locations, pilots
│   ├── abilities.c   pilot special abilities
│   ├── victory.c     the ending: celebration, flight home, epilogue crawl, medal
│   ├── shop.c        the hangar: upgrades between planets
│   ├── records.c     survival records table (records.txt)
│   ├── save.c        checkpoint and won wars (save.txt next to the high score)
│   ├── game.c        gameplay: waves, collisions, score, HUD, camera shake
│   ├── player.c      player ship
│   ├── enemies.c     enemy types and their behaviour
│   ├── boss.c        capital ship bosses
│   ├── powerups.c    shield, triple laser, repair
│   ├── bullets.c     lasers and homing missiles
│   ├── particles.c   explosions, sparks, engine trails
│   └── starfield.c   parallax background
├── assets/           images, fonts (sans.ttf is Liberation Sans, SIL OFL, see LICENSE-sans.txt), audio/
├── packaging/        Info.plist for the macOS app bundle
├── tools/gen_audio.py  synthesizes every sound and music track
├── tools/gen_art.py    draws the new ships, planets, nebulae, pilot portraits and ground-run art
├── Makefile
└── CMakeLists.txt
```

## Roadmap

- Sprite-sheet animations for explosions and ships

## Testing shortcuts

`RF_START_WAVE=7 ./rebellion-fighter` starts at a later wave (`RF_START_WAVE=9` goes straight to the last planet, handy for seeing the ending), `RF_CREDITS=5000` starts with money for the hangar, `RF_QUICK_WAVES=1` ends each wave after 3 kills and gives bosses only 20 hull points (handy for checking bosses and hyperspace jumps).

## Saves

The game keeps `highscore.txt`, `save.txt` and `records.txt` (survival records) in the user's data folder (`SDL_GetPrefPath`): `~/.local/share/RebellionFighter/RebellionFighter/` on Linux, `~/Library/Application Support/RebellionFighter/RebellionFighter/` on macOS, `%APPDATA%\RebellionFighter\RebellionFighter\` on Windows. Delete `save.txt` to reset the campaign progress.

## Audio

All music, sound effects and voices are made from scratch by `tools/gen_audio.py` (additive synthesis plus espeak-ng with a radio filter), so they are original and safe to ship. To change them, edit the script and run `python3 tools/gen_audio.py` (needs numpy, scipy, ffmpeg and espeak-ng).
