# Making a release (outline)

Not set up yet. This is the plan for when a downloadable build is wanted:
what a release is, what has to be added to the repository first, and the
steps. Nothing here is needed to build or play from source.

## What a release is

One zip per platform that runs with nothing installed:

```
behemoth-<version>-linux-x86_64/
    behemoth.x86_64            Godot's export template with the project's .pck embedded
    behemoth_gd.Linux.so       the engine + AI extension, next to the executable
    LICENSE                    GPL-2.0
    NOTICES.txt                Godot's licence and third-party notices, godot-cpp's, the Colossus artwork credit
    README.txt                 how to start, where saves go, where the source is
```

and the same for `windows-x86_64` (`behemoth.exe`, `behemoth_gd.Windows.dll`).
Godot copies a GDExtension's library beside the exported executable by
itself, from the paths in `gui/behemoth.gdextension`.

The command-line tools (`game_sim`, `battle_lab`) are for development and
are not shipped; anyone who wants them builds from source.

Targets: Linux x86_64 and Windows x86_64, the two `behemoth.gdextension`
lists. macOS and Android (DESIGN.md M7) each need a library entry, a build
of the extension and an export preset of their own; out of scope for a
first release.

## To add to the repository first

1. **`gui/export_presets.cfg`** with two presets, "Linux" and "Windows
   Desktop", created once in the Godot editor (Project > Export) and
   committed. Settings that matter: embed the .pck; exclude `selftest.gd`,
   `monkey_test.gd`, `.tools/*` and `extension/*` from the export; x86_64
   only.
2. **A version.** `config/version` in `gui/project.godot`, shown in the
   window title or the new-game panel, and matching the git tag
   (`v0.1.0`). One place only; the extension does not need its own.
3. **A portable Linux library.** Add to `gui/extension/CMakeLists.txt`,
   for Release: `-static-libstdc++ -static-libgcc`, strip symbols, and
   build on the oldest Ubuntu runner still supported, so the library loads
   on older distributions (it is glibc, not libstdc++, that then sets the
   floor).
4. **The Windows output directory.** With the Visual Studio generator the
   DLL lands in `gui/bin/Release/`; set
   `RUNTIME_OUTPUT_DIRECTORY_RELEASE` (and `LIBRARY_...`) to `gui/bin` so
   the export finds it. Link the MSVC runtime statically (`/MT`,
   `CMAKE_MSVC_RUNTIME_LIBRARY`) so no redistributable is needed; godot-cpp
   must be built the same way.
5. **The GUI in CI.** Today CI builds and tests only the engine and AI. Add
   a job per OS that builds the extension and runs
   `godot --headless --path gui --script res://selftest.gd`, so a release
   is never the first time the Windows GUI is built.
6. **`NOTICES.txt`**: Godot is MIT and requires its copyright notice and
   its third-party list (`COPYRIGHT.txt` in Godot's source) to accompany
   binaries; godot-cpp is MIT; the artwork credit is in
   `gui/assets/README.md`.

## Steps, once the above exists

By hand the first time, then as a GitHub Actions workflow triggered by a
`v*` tag (matrix: `ubuntu-22.04`, `windows-latest`):

1. **Check `main`.** CI green; `ctest --preset release`; both headless GUI
   checks (`selftest.gd`, `monkey_test.gd`); play a few turns by hand
   against `strong()`.
2. **Set the version** in `project.godot`, note what changed since the
   last tag, commit, and tag: `git tag -a v0.1.0 -m "..."`.
3. **Build the extension**, Release, on each OS (gui/README.md step 2).
4. **Get Godot and its export templates** of exactly the same version
   (`Godot_v<ver>-stable_export_templates.tpz`, unpacked to
   `~/.local/share/godot/export_templates/<ver>.stable/` on Linux,
   `%APPDATA%\Godot\export_templates\<ver>.stable\` on Windows). Pin the
   version in the workflow.
5. **Export:**

       godot --headless --path gui --import
       godot --headless --path gui --export-release "Linux" ../dist/linux/behemoth.x86_64
       godot --headless --path gui --export-release "Windows Desktop" ../dist/windows/behemoth.exe

   Both can be exported from one machine, as long as the other OS's
   extension library has been built and copied into `gui/bin/` first; in
   CI each OS simply exports its own.
6. **Smoke-test the exported build**, not the project: start it on a
   machine (or container) without Godot or a compiler, and run a headless
   whole game with it (`behemoth.x86_64 --headless --script res://selftest.gd`
   needs the script kept in the export; otherwise start a watch-the-AI
   game and take a `--shot`).
7. **Package**: add `LICENSE`, `NOTICES.txt`, `README.txt`; zip each
   platform's folder as `behemoth-<version>-<platform>.zip`; write
   SHA-256 sums.
8. **Publish**: `git push --tags`, then
   `gh release create v0.1.0 dist/*.zip dist/SHA256SUMS --notes-file ...`.
   GitHub attaches the source archive for the tag, which is what GPL-2.0
   needs: the complete corresponding source offered alongside the
   binaries.

## Things to decide then, not now

- **Windows SmartScreen** warns about unsigned executables. Signing costs
  a certificate; an unsigned zip with a note in the README is the usual
  start for a hobby project.
- **Saves and snapshots** go to `saves/` and `snapshots/` in the
  repository when run from source and to Godot's `user://` folder in an
  export (`gui/main.gd`). That branch has never run: check it in the first
  exported build, and say in `README.txt` where the folder is.
- **Default AI settings.** `strong()` assumes a desktop with cores to
  spare; a release may want a difficulty choice (rollout count is the
  cheap knob, DESIGN.md §6.4).
- **Legal check before the first public binary** (DESIGN.md §10): no
  rulebook text or original art in the package, the name "Titan" used only
  descriptively, the Colossus credit present.
- **Linux packaging beyond a zip** (AppImage, Flatpak): only if someone
  asks.
