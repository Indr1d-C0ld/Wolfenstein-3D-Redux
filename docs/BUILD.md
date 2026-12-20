# Building Officina 041

[Italian project overview](../README.md) · [License](../LICENSE) · [ECWolf notices](ECWolf-NOTICES.txt)

Wolfenstein 3D Redux is an unofficial, single-player experiment. Officina is a three-floor industrial expedition built around a deterministic generator, native ECWolf combat and indexed VGA art. The repository ships source and illustrated documentation. Commercial game data and generated game packages stay on your machine.

## Start with the map

Node.js 26 is sufficient. There is no npm install step. Run from the repository root.

~~~sh
node 005-generatore/genera.mjs --seed 42 --out .re/demo42
node 005-generatore/valida.mjs .re/demo42/mappa.json
(cd 005-generatore && node --test)
node strumenti/verifica-005.mjs
(cd 004-vga && node test/run.mjs)
~~~

Open the resulting SVG in any browser. Open [the VGA lab](../004-vga/index.html) from disk to experiment with the software renderer. Its default scene uses synthetic data. The **Pianta** tab accepts the generated JSON. The lab tests its own renderer and does not launch ECWolf.

## Native target

The scripts assume Debian-style x86-64 Linux paths, Bash, Git, curl, dpkg-deb, sha256sum, a C/C++ toolchain, CMake, Ninja, Node.js 26 and Python 3.13. The build references SDL2 and SDL2_mixer shared libraries in `/lib/x86_64-linux-gnu`. Install the corresponding runtime packages through your distribution. The build helper downloads the SDL development files and SDL2_net runtime listed in [the checksum manifest](../strumenti/dipendenze.sha256) and extracts them locally. Zenity is optional for the launcher. Install DejaVu Sans Mono Bold for Italian graphics.

The tested Python modules are Pillow 11.1, NumPy 2.2, SciPy 1.15 and OpenCV 4.10. Use your distribution packages or a virtual environment with Pillow, numpy, scipy and opencv-python-headless. Allow several GB of free space. Sprite generation uses multiple worker processes. Use a fresh checkout with a short path without spaces.

1. Supply the eight uppercase files from your registered six-episode DOS game under `pre_assets/Wolf3D/WOLF3D/WOLF3D/`. The shareware edition is a different dataset. No DOS executable is required for 041.
2. Run the following in order. The first step needs network access on a fresh machine. It clones [the pinned ECWolf revision](https://github.com/ECWolfEngine/ECWolf/tree/8fbaf4e47c2e0314840bed557287bd505c80d7ce), applies patches 006, 009 and 010 in a separate tree, and generates the Ninja commands used by the final step.
3. Select a loadout with 1, 2 or 3. Start with a low-risk exploration run before combat.

~~~sh
bash strumenti/compila-010.sh
bash strumenti/assets041.sh
python3 strumenti/compila024.py --041 --qa
./strumenti/contatto041.sh en 42 visita avanzata avanzata wasd
./strumenti/contatto041.sh en 42 azione avanzata avanzata wasd
~~~

Required game files are `AUDIOHED.WL6`, `AUDIOT.WL6`, `GAMEMAPS.WL6`, `MAPHEAD.WL6`, `VGADICT.WL6`, `VGAGRAPH.WL6`, `VGAHEAD.WL6` and `VSWAP.WL6`. The assets script reduces the pinned engine palette to six bits per channel and checks its SHA-256 digest. It builds local overlays from this palette and the supplied data. Keep the files in place for subsequent launches.

The last build creates the regular `contatto041` and diagnostic `prova041` executables. Use the launcher script to select the matching engine, data overlays and profile. It also generates a campaign from the seed. Menu entries for earlier experiments can require their own builds. The 041 instructions target the 041 entry.

## Playing

WASD moves and the mouse turns. Left click fires, R reloads and E interacts. Tap for a normal sliding door, panel, lever or supplies. Hold for a service door, crate or valve. Turning away cancels a pending interaction. Damaged doors and crates take less effort. A live valve takes longer to close. Use I for inventory, J for objectives, P for progression and G for achievements.

Find the gold key, activate the boiler, reach the pump for the silver key and find the exit. A hidden branch offers an optional reward. A seed fixes the generated layout. Combat outcomes still depend on timing, enemies and player choices.

## Checks and troubleshooting

~~~sh
bash strumenti/banco041.sh
python3 strumenti/test041.py
python3 strumenti/anteprima041.py
bash strumenti/resistenza041.sh
~~~

The headless scenario drives inputs in the QA build. It checks contact timing, cancellation, locks and damaged props. The gallery is written to `analisi/041-banco.html`. The QA run may write hundreds of MB of local frames. Never add those frames or generated packages to a public commit.

* **Missing palette or texture bank** — complete the assets step before launching. The scripts intentionally stop on a mismatch.
* **A patch fails to apply** — check the ECWolf commit and build in a fresh checkout. The integration scripts match specific upstream code.
* **No graphics device** — the gameplay launcher needs a desktop session. The QA scripts use SDL dummy drivers.
* **Profile conflicts** — use a distinct name such as `ECWOLF_PROFILO=redux-test` for a new run. Profiles and the shared achievement album live under `.re/`. Preserve that directory if you need your saves.

The local reference build used cached upstream sources and SDL files. A clean network download depends on the package versions in the Debian mirror. Windows, macOS, multiplayer and dedicated servers are outside this release.
