#!/usr/bin/env bash
# Starts the GUI (after ./build.sh). Arguments go to Godot: ./run.sh -- --shot board.png
set -euo pipefail
cd "$(dirname "$0")"
godot=$(command -v godot || ls gui/.tools/Godot_v*_linux.x86_64 2>/dev/null | tail -n 1) || true
[ -n "$godot" ] && [ -e gui/bin/behemoth_gd.Linux.so ] || { echo "run.sh: run ./build.sh first" >&2; exit 1; }
exec "$godot" --path gui "$@"
