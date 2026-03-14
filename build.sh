#!/bin/bash
# Shadow Heist V1.0 — build script (run from bash shell)
# Usage: bash build.sh

export PATH="/c/msys64/mingw64/bin:$PATH"

cd "$(dirname "$0")"

gcc \
    -Isrc \
    -I"C:/raylib-5.0_win64_mingw-w64/include" \
    -L"C:/raylib-5.0_win64_mingw-w64/lib" \
    -o shadow_heist_v1.exe \
    src/main.c src/game.c src/player.c src/guard.c src/map.c \
    src/objects.c src/game_camera.c src/hud.c src/menu.c src/lore.c \
    src/setup.c src/minigames.c src/levels.c src/levels_data.c \
    src/npc.c src/utils.c \
    -lraylib -lopengl32 -lgdi32 -lwinmm -w -O2

if [ $? -eq 0 ]; then
    echo "Build successful: shadow_heist_v1.exe"
    echo "Copy raylib.dll next to the exe before running."
else
    echo "Build FAILED — check errors above."
fi
