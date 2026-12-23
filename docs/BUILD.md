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

## The new engine: procedural levels, Foundry and Districts

![The Foundry in the new engine, 960 × 540 in 256 colours](images/043-fonderia.png)

Officina is moving from ECWolf to its own **C++20 and SDL3** engine at **960 × 540** in **256 colours**. From the title screen you pick a level generated from a seed or one of two hand-written maps. Release 041 stays playable as the reference.

~~~sh
bash engine/costruisci.sh          # CMake, Ninja, a C++20 compiler and SDL3 3.2 or later
engine/build/officina data
engine/build/prove                 # rules, generator, simulated games, 256-colour check
engine/build/officina-banco data tempi 8
~~~

Controls: WASD and mouse, click to fire, `1` `2` `3` or the wheel to switch weapon, `R` reload, `E` use and take, `V` or right button knife, `G` or middle button grenade, `X` drag a body, `H` heal, `I` inventory, `Space` jump, `Ctrl` crouch, `Shift` walk, `Tab` floor plan, `F2` change look, `F3` timings, `F11` full screen, `F12` screenshot.

### Levels from a seed

![Four rooms from generated levels, repository assets only](images/046-livelli.png)

The same seed always gives the same level. Choose a size (small, medium, large) and a district: **Castello** (castle), **Bunker** or **Officine** (works), each with its own materials, typical rooms and palette.

- **Mission.** Two to four locks per level: gold key, silver key, portcullis with a lever, magnetic door with an electrical panel. None can be bypassed. Loops, shortcuts and secret passages keep the route from being a single line.
- **Rooms with a purpose.** Sixteen kinds, from refectory to crypt, with vaults, columns, pits, galleries and courtyards. Furniture comes in recognisable groups.
- **Never deserted.** An independent checker rereads every level and rejects bare rooms, empty stretches, dead ends without a reward, unlit rooms and ammunition shortages.
- **Plan and summary.** `Tab` shows what you have seen, with doors coloured by lock. The exit screen gives the share of enemies, secrets and treasure.

![Floor plan of seed 77, Bunker district](images/046-pianta.png)

| Check | Result |
|---|---|
| 1,420 seeds checked (300 small, 1,000 medium, 120 large) | all valid, 1.3–1.4 attempts on average |
| Average medium level | 39 rooms and corridors, 468 objects of 46 kinds, 42 enemies, 4 crates |
| 704 games by a simulated player | 583 won, 121 lost, none stuck |

The simulated player is there to find dead stops. Pace and difficulty still need manual play.

~~~sh
engine/build/officina data --genera 77 --grandezza 2 --quartiere bunker
engine/build/officina-genera scrivi 77 level.map 2          # write: seed, file, size 1 to 3
engine/build/officina-genera lotto 1 100 2                  # batch: check a hundred seeds
engine/build/officina-genera gioca 1 20 2                   # play: simulate twenty levels
engine/build/officina-genera gioca 1 20 2 -1 1              # the same levels, quietly; 2 for assault
python3 strumenti/pianta046.py level.map plan.png 14        # draw the floor plan, needs Pillow
~~~

### Loot

![An open crate offers two pieces; the card compares the one you look at with the weapon you carry](images/047-cassa.png)

You carry a pistol, two long guns and six pockets, so every find is a choice.

| Tier | Colour | Base rate | What changes |
|---|---|---:|---|
| Comune (common) | bone grey | 60% | plain weapon |
| Da campo (field) | green | 24% | one attachment |
| Scelto (select) | blue | 11% | two attachments |
| Cimelio (heirloom) | gold | 4% | two attachments and a trait |
| Unico (unique) | red | 1% | a name, a story and two traits; one per expedition |

- **Crates.** Each offers two pieces and gives one. Those behind a lock or a secret start from a higher tier. If nothing Select or better turns up, the next crate has better odds.
- **Six attachments.** Long magazine, stock, sight, silencer, heavy barrel, tuned spring. Fit them to the weapon in hand from the inventory.
- **Enemies show what they carry.** The key hangs from the officer's belt. Weapons, magazines, serums, medals and the area map drop to the floor.
- **Treasure is money.** At the exit a shop sells weapons, attachments, ammunition and care, and buys the weapon you give up.
- **Never empty-handed.** Essential ammunition does not depend on rarity, and every level starts with at least 72 short rounds.

| Four weapons | Inventory |
|---|---|
| ![P38, MP40, K98 and rotary gun in first person](images/047-armi.png) | ![Inventory with three weapons and six pockets](images/047-inventario.png) |
| **A key you can see** | **The shop** |
| ![A guard with the gold key on the belt](images/047-chiave.png) | ![Shop between levels](images/047-bottega.png) |

### Combat

![A German shepherd leaps while a guard takes aim](images/048-cane.png)

The weapon you carry decides how you play. With a silenced P38 you move through the dark and take enemies one at a time from behind. With the rotary gun you keep a whole squad's heads down.

| Weapon | What it is for | What it costs |
|---|---|---|
| P38 | accurate, can be silenced | one shot at a time |
| MP40 | controls a room, quick to reload | low damage, spreading shots |
| K98 | long range, goes through wooden crates | five rounds, slow reload |
| Rotary gun | pins down anyone in cover | slows you, spins up before firing, very long reload |
| Knife | silent kill from behind | of little use face to face |

- **Hits that matter.** A head shot does two to three times the damage. A hit to the arm spoils the aim, then the weapon drops. A hit to the leg leaves a limp.
- **Suppressive fire.** Near misses make guards, SS and officers duck. The mutant does not care.
- **Active reload.** Press `R` again inside the golden stretch of the bar and the reload ends at once. Miss it and the weapon jams.
- **Grenades.** Three at most. Anyone who sees one leaves cover. Enemies throw them too, and a marker shows which side they landed on.
- **Silence.** A head shot or a blade from behind leaves no time to shout. A body in the light is noticed from ten cells, in the dark only from close by, so you can drag it away.
- **Squad.** While an officer lives, one man covers and one flanks. Once he falls, nobody knows what to do for a few seconds.
- **Dog.** It follows scent, runs and bites, but cannot open doors.

| Knife | Grenade | Active reload |
|---|---|---|
| ![Knife behind a guard](images/048-coltello.png) | ![Stick grenade thrown at two enemies](images/048-granata.png) | ![Active reload bar and nearby grenade marker](images/048-ricarica.png) |

The simulated player tackles the same levels in two ways. Averages over games won, 80 medium levels per style:

| | Quiet, P38 | Assault, rotary gun |
|---|---:|---:|
| Won | 70 of 80 | 61 of 80 |
| Alarms | 7.8 | 14.9 |
| Silent kills | 1.8 | 0 |
| Rounds fired | 67 | 180 |
| Enemies disarmed | 1.4 | 5.9 |

### Hand-written maps and assets

**Foundry and Districts.** The Foundry is a single room: cross the hall, pull the lever on the gallery and leave through the goods lift. `engine/build/officina data --mappa quartieri` opens the Districts: a vaulted refectory, an office, cells, a laboratory, a kitchen and ring galleries. Each map has its own 256-colour palette, derived from the surfaces it uses.

![The Districts with repository assets only](images/044-quartieri.png)

**Furniture, treasure, loot and dog.** Fifty-two objects and an animated German shepherd are original models written in `strumenti/oggetti044.cpp` and rendered as flat-shaded sprites. The asymmetric ones have **16 angles**. `python3 strumenti/serie042.py oggetti` rebuilds them; `python3 strumenti/oggetti044.py rifai 52 53` renders only the listed models again.

**Enemies.** Guard, SS, officer, mutant and dog differ in health, pace, behaviour and look. The four soldiers are original models written in `strumenti/soldati049.cpp`: a skeleton is posed and captured from **8 or 16 angles**, 1,848 images in all. A soldier firing sideways is seen from the side, and one facing away keeps his back to you while aiming. A leg wound leaves a limp, an arm wound means firing one-handed, and a shot from behind drops him forward.

![Four enemies fire in different directions and none of them faces the camera](images/049-scontro.png)

| The same shot from eight angles | Sixteen gestures of the guard |
|---|---|
| ![Guard, SS, officer and mutant firing, seen from eight angles](images/049-angoli.png) | ![Walk, run, aim, one-handed fire, reload, throw, limp, pain and fall](images/049-gesti.png) |

`python3 strumenti/serie042.py soldati` renders them again: about 23 minutes of CPU time, shared between cores. `python3 strumenti/soldati049.py foglio test.png guardia mira fuoco0` draws only the listed poses.

If you own Wolfenstein 3D, `cast` and `pareti` do for the other enemies and for the classic walls what `classica` does for the guard; the results stay in `data/locale/`. The 1992 game drew aiming, firing, pain and death from the front only: for the other sides, and for the new gestures, the engine uses the repository models.

The first-person weapons, knife and grenade are original models rendered by `strumenti/arma043.cpp`; a full rebuild takes several minutes. If you own Wolfenstein 3D, `python3 strumenti/serie042.py classica` redraws the 1992 guard at four times the resolution from your own `VSWAP.WL6` (in `pre_assets/Wolf3D/WOLF3D/WOLF3D/`) and writes it to `data/locale/`, which is never committed. It needs Python with NumPy, SciPy and Pillow, plus the game palette in `.re/run/lab/gamepal.dac`.
