#!/bin/sh
# Builds "Rebellion Fighter.app", one universal app for Apple Silicon and Intel Macs.
# Uses the official SDL2 frameworks from libsdl.org (universal binaries) instead
# of Homebrew, which has no Intel packages any more. Run from RebellionFighter/.
set -eu

SDL_VER=2.32.10
IMAGE_VER=2.8.12
TTF_VER=2.24.0
MIXER_VER=2.8.2
MIN_MACOS=10.13

work=build/macos
app="dist/Rebellion Fighter.app"
rm -rf "$work" "$app"
mkdir -p "$work/fw" "$work/inc/SDL2" "$app/Contents/MacOS" "$app/Contents/Resources" "$app/Contents/Frameworks"

fetch() { # repo tag file
    curl -fsSL --retry 3 -o "$work/$3.dmg" "https://github.com/libsdl-org/$1/releases/download/$2/$3.dmg"
    mnt="$work/mnt-$3"
    mkdir -p "$mnt"
    hdiutil attach -quiet -nobrowse -readonly -mountpoint "$mnt" "$work/$3.dmg"
    # The macOS framework, either at the top of the image or inside an xcframework.
    fw=$(find "$mnt" -maxdepth 1 -name '*.framework' | head -n 1)
    if [ -z "$fw" ]; then
        fw=$(find "$mnt" -path '*macos*' -name '*.framework' -prune | head -n 1)
    fi
    [ -n "$fw" ] || { echo "no framework in $3.dmg"; exit 1; }
    ditto "$fw" "$work/fw/$(basename "$fw")"
    hdiutil detach -quiet "$mnt"
}

fetch SDL       "release-$SDL_VER"   "SDL2-$SDL_VER"
fetch SDL_image "release-$IMAGE_VER" "SDL2_image-$IMAGE_VER"
fetch SDL_ttf   "release-$TTF_VER"   "SDL2_ttf-$TTF_VER"
fetch SDL_mixer "release-$MIXER_VER" "SDL2_mixer-$MIXER_VER"

# The code includes <SDL2/SDL_image.h> etc., so gather every framework's headers in one SDL2/ folder.
for f in "$work"/fw/*.framework; do
    for h in "$f"/Headers/*.h; do ln -sf "$PWD/$h" "$work/inc/SDL2/"; done
done

clang -std=c99 -O2 -Wall -Wextra \
    -arch arm64 -arch x86_64 -mmacosx-version-min=$MIN_MACOS \
    -I"$work/inc" -F"$work/fw" \
    src/*.c -o "$app/Contents/MacOS/rebellion-fighter" \
    -framework SDL2 -framework SDL2_image -framework SDL2_ttf -framework SDL2_mixer \
    -Wl,-rpath,@executable_path/../Frameworks -lm

for f in "$work"/fw/*.framework; do ditto "$f" "$app/Contents/Frameworks/$(basename "$f")"; done
cp packaging/Info.plist "$app/Contents/"
# Inside an .app SDL_GetBasePath() is Contents/Resources/, where the game looks for assets/.
cp -R assets "$app/Contents/Resources/"

# Ad-hoc signature, required on Apple Silicon.
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict "$app"
lipo -info "$app/Contents/MacOS/rebellion-fighter"
otool -L "$app/Contents/MacOS/rebellion-fighter"

ditto -c -k --keepParent "$app" RebellionFighter-macOS.zip
echo "built RebellionFighter-macOS.zip"
