A modern implementation of the Titan board game.

## Build

    cmake --preset dev        # Debug + sanitizers; or: release
    cmake --build --preset dev
    ctest --preset dev

Needs CMake 3.24+ and a C++20 compiler (GCC, Clang or MSVC).

## Licence

GPL-2.0-only, see [LICENSE](LICENSE). Static game data is derived from the
[Colossus](https://github.com/cleka/colossus-titan) project (GPLv2).

Design and plan: [docs/DESIGN.md](docs/DESIGN.md).
