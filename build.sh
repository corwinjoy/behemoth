#!/usr/bin/env bash
# Builds everything from a fresh clone (Linux): the engine, AI, tests and tools
# into build/release, the GUI's extension into gui/bin, and - if no `godot` is
# on the PATH - a portable Godot into gui/.tools. Then ./run.sh starts the GUI.
#
#   ./build.sh           build
#   ./build.sh --test    build, then run the tests and the GUI's self-test
#
# Safe to run again: only what changed is rebuilt. Windows: gui/README.md.
set -euo pipefail
cd "$(dirname "$0")"
GODOT_VERSION=4.7.2  # used only if Godot has to be downloaded; any 4.5+ will do

for tool in cmake git python3 c++; do
    command -v "$tool" >/dev/null || { echo "build.sh: $tool not found. On Ubuntu: sudo apt install build-essential cmake git python3" >&2; exit 1; }
done

find_godot() { command -v godot || ls gui/.tools/Godot_v*_linux.x86_64 2>/dev/null | tail -n 1; }

cmake --preset release
cmake --build --preset release -j "${JOBS:-$(nproc)}"  # a bare -j is unlimited: it ran a 30 GB laptop out of memory
cmake -S gui/extension -B build/gui -DCMAKE_BUILD_TYPE=Release
cmake --build build/gui -j "${JOBS:-$(nproc)}"

godot=$(find_godot) || true
if [ -z "$godot" ]; then
    name=Godot_v${GODOT_VERSION}-stable_linux.x86_64
    echo "Downloading $name into gui/.tools"
    mkdir -p gui/.tools
    curl -fL --retry 3 -o "gui/.tools/$name.zip" "https://github.com/godotengine/godot/releases/download/${GODOT_VERSION}-stable/$name.zip"
    python3 -m zipfile -e "gui/.tools/$name.zip" gui/.tools
    rm "gui/.tools/$name.zip"
    chmod +x "gui/.tools/$name"
    godot=gui/.tools/$name
fi

# Godot's imported copies of the artwork (gui/.godot, not committed).
"$godot" --headless --path gui --import >/dev/null

if [ "${1:-}" = --test ]; then
    ctest --preset release
    "$godot" --headless --path gui --script res://selftest.gd
fi
echo "Built. Start the game with ./run.sh"
