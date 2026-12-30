# Writing a mod for Officina

[Versione italiana](MOD.md)

A mod is a folder. It holds images, sounds, palettes, maps, rules and dialogue that cover the game's own, without touching its files. There is nothing to compile and no code to write: a drawing program and a text editor are enough. The game is in Italian, so file names and keywords are too; this guide translates them.

![The mod page](images/059-mod.png)

## In two minutes

1. From the title open **Mod** and press `N`: the game creates `mia-mod-1` with everything in place.
2. Press `C`, choose a group of materials and press `Enter`: the game copies its files, already named correctly.
3. Press `O` to open the folder, retouch what you like and put it in your mod.
4. Back on the page, press `R` to reread, turn the mod on with `Enter` and leave with `Esc`.

Mods live in `~/.local/share/Officina/stanza042/mod` on Linux and in `%APPDATA%\Officina\stanza042\mod` on Windows. To install someone else's, copy its folder there.

| Key | What it does |
|---|---|
| `Up` `Down` | choose a mod |
| `Enter` | turns it on or off |
| `Page Up` `Page Down` | change the order: if two mods touch the same thing, **the lower one wins** |
| `N` | creates a starter mod |
| `C` | shows the game's materials and copies them |
| `O` | opens the folder |
| `R` | rereads the folders after a change |
| `Esc` | returns to the title and applies your choices |

## The folder

~~~text
mia-mod-1/
  mod.txt              name, author, version, description
  regole.txt           rules: weapon, enemy, environment, physics and garrison life values
  voci.txt             voices: what the soldiers say to each other
  immagini/            images: PNG, plus ancore.txt (anchors)
  suoni/               sounds: WAV
  palette/             .pal or .gpl
  mappe/               maps from the editor
~~~

Include only what you change: a mod can be a single image.

### mod.txt

~~~text
nome Edera
autore Officina
versione 1.0
gioco 0.59.0
richiede another-folder
descrizione The brick walls have been left to themselves.
~~~

`nome`, `autore`, `versione` and `descrizione` are name, author, version and description. `gioco` is the minimum version of Officina: the mod cannot be turned on in an older one. `richiede` (requires) is the folder name of another mod, which must be on and higher in the list. Lines starting with `;` are ignored.

### Images

Ordinary PNG files, full colour or indexed, not interlaced. **The file name is that of the image to cover**: `mattone.png`, `arma.fucile.ferma.png`, `n.guardia.fermo.0.png`.

- **Surfaces, icons and effects** keep the original size. Walls, floors and ceilings are 128 × 128.
- **Weapons in hand, objects and enemies** may change size, up to 1024 × 1024.
- **Colours become those of the district palette**: each pixel takes the nearest one. Above 250 colours per image, the most similar are merged.
- **Transparency** is on or off: below half, the pixel is empty. In a surface an empty pixel turns black.
- **`ancore.txt`** gives the point the image rests on, in pixels from the top left corner: `arma.fucile.ferma 92 229`. Ending the line with `luce` makes the figure glow in the dark. Without it, the original anchor is used, in proportion.

![The game's materials, with a preview and the name of each image](images/059-materiali.png)

### Sounds

16-bit WAV, mono or stereo, at any sample rate: `sparo_fucile.wav`, `porta.wav`. The game converts them to mono at 32,000 Hz.

A gunshot has several takes (`sparo~1.wav`, `sparo~2.wav`) and sometimes a distant version (`sparo_fucile.lontano.wav`). Covering `sparo.wav` covers them all: only your file is heard. You can also cover a single take. `sparo_nemico.wav` applies to every enemy; `nemico_pistola`, `nemico_mitra` and `nemico_fucile` to those carrying a pistol, submachine gun or rifle. Reloads work the same way: `ricarica.wav` covers the whole gesture for every weapon, the `mec_*.wav` files (release, insert, cartridge, bolt) a single moment.

### Palettes

One per district: `castello`, `bunker`, `officine`, `cisterne`, `scalo`, `fonderia`, `quartieri`. Use a GIMP `.gpl` or a 768-byte `.pal`.

Images look up the palette colour nearest to their own. Tinting everything blue therefore changes little: what matters is **which colours are there**. Remove the reds and bricks turn brown; leave only greys and you get black and white.

![The same room with the Cinegiornale mod](images/059-cinegiornale.png)

### Maps

`.map` files from the editor, which the game saves in `mappe/`. Those of an active mod appear under **Un livello solo** (a single level), in the Luogo (place) entry.

They are text files and can also be written by hand. The game checks them before use and rejects any that break these limits:

| What | Limit |
|---|---|
| `pianta` (floor plan) | 3 to 128 cells per side, rows of equal length, no empty rows |
| `partenza` (start) | required |
| start, objects, enemies, patrols and views | inside the plan |
| heights (`f` `c` `s0` `s1` `rialzo` `scarto`, and the third coordinate) | -100 to 100 |
| `presidio` (garrison) | 0 to 2000 |
| `chi`, the rank | 0 to 20 |
| radius of a light | 0 to 64 |
| objects, enemies | at most 10000 and 2000 |

With the line `quieta` (quiet) on its own, nobody on that map leaves his post to eat, sleep or talk.

Decimals use a point. Windows line endings are fine.

### regole.txt

~~~text
arma fucile
  nome Il lungo
  danno 130
nemico guardia
  vita 45
~~~

A new mod's file already lists everything, with the game's values and a `;` in front: remove the `;` from what you want to change. Use a point for decimals. Times are in seventieths of a second, distances in map cells.

Weapons (`arma`): `pistola` pistol, `mitra` submachine gun, `fucile` rifle, `rotante` rotary gun, `doppietta` shotgun, `balestra` crossbow, `segnalatore` flare gun, `lanciafiamme` flamethrower.

| Entry | Meaning | From, to |
|---|---|---|
| `nome` | name shown in the game | 20 characters |
| `prezzo` | shop price | 100, 99999 |
| `danno` | damage per shot, or per pellet | 1, 500 |
| `sorte` | random extra damage | 1, 200 |
| `testa` | headshot damage | 1, 999 |
| `cadenza` | time between shots | 2, 300 |
| `caricatore` | magazine size | 1, 200 |
| `ricarica` | reload time | 20, 600 |
| `avvio` | delay before the first shot | 0, 120 |
| `cono` `moto` `apre` | spread standing, moving, in a burst | 0, 0.3 |
| `calcio` | recoil | 0, 8 |
| `rumore` | how many cells away it is heard | 0, 60 |
| `peso` | walking speed with it in hand: 1 is normal | 0.4, 1.4 |
| `cala` | damage lost over distance | 0, 0.3 |
| `gittata` | reach of the flamethrower, and where the shotgun weakens; other weapons ignore it | 2, 80 |
| `pallini` | pellets per shot | 1, 24 |
| `automatica` `trapassa` | automatic, piercing: `sì` or `no` | |

Weapon sections: write `foggia`, then weapon, section and variant, for example `foggia mitra.canna.3`. The sections are `canna` barrel (variants 1-3), `castello` receiver (1-3), `presa` grip (1-2), `mira` sights (1-3) and `alimentazione` feed (1-2). Values are **percentages added to or taken from** the weapon's figures, from -60 to 100; whatever you leave out stays as it is. Next to each one, a new mod's file writes its name in the game.

| Entry | What it changes |
|---|---|
| `danno` `portata` `colpi` `passo` | damage, hold over distance, magazine size, walking speed: more is better |
| `ricarica` `cono` `moto` `rinculo` `rumore` | reload time, spread standing and moving, recoil, noise: less is better |

~~~text
foggia mitra.canna.3
  rinculo -30
  rumore 20
~~~

The drawings can be covered too: `sz.mitra.2.ferma.png` is variant 3 of the submachine gun barrel, at rest (the thirteen sections are counted from 0, in the order above). Paint, wear and notches only recolour the original material colours: a weapon redrawn in colours of its own stays as you made it.

Enemies (`nemico`): `guardia` guard, `ss`, `ufficiale` officer, `mutante` mutant, `cane` dog, and the commanders `castellano` `primario` `fonditore` `palombaro` `capostazione`.

| Entry | Meaning | From, to |
|---|---|---|
| `vita` | health | 1, 5000 |
| `svelto` | speed: 1 is normal | 0.3, 2.5 |
| `mira` | more or less time before firing | -20, 60 |
| `raffica` | shots in a row | 0, 12 |
| `danno` | damage per shot | 0, 90 |
| `piega` | how easily a hit staggers them, out of 100 | 0, 100 |
| `saldo` | how much morale drives them: 0 never falls back | 0, 3 |

Environment: write `ambiente` on its own, with no name after it. Values are percentages: 100 is the game as it is.

| Entry | What it is | From, to |
|---|---|---|
| `muri` | how much walls, columns and crates withstand: 50 is half, 0 means they never give way | 0, 1000 |
| `porte` | how much doors withstand; 0, they cannot be torn off | 0, 1000 |
| `arredi` | how much furniture withstands; 0, it does not break | 0, 1000 |
| `scoppi` | how hard explosions hit walls, columns, crates and doors | 0, 1000 |

~~~text
ambiente
  muri 50
  scoppi 200
~~~

Physics: write `fisica` on its own. These values are percentages too.

| Entry | What it is | From, to |
|---|---|---|
| `gravita` | how fast furniture and rubble fall; walking does not change | 10, 300 |
| `spinte` | how far shots, blasts and footsteps move things; 0, everything stays put | 0, 1000 |
| `urti` | how much falling or rolling things hurt and break | 0, 1000 |

~~~text
fisica
  gravita 40
  spinte 200
~~~

Garrison life: write `vita` (life) on its own. With a number next to it, under an enemy, `vita` is his health instead.

| Entry | What it is | From, to |
|---|---|---|
| `pause` | how many in a hundred may be busy at the same time; 0, nobody leaves his post. The default is 45 | 0, 90 |
| `parole` | how much they feel like talking, in percent | 0, 400 |
| `sonno` | how sleepy they are, in percent | 0, 400 |

~~~text
vita
  pause 70
  sonno 200
~~~

### voci.txt

Dialogue. Copy the game's own from the materials page, group `voci`: the top of the file explains the format.

~~~text
[ozio caffe]
A: Questo caffè è di ghiande.
B: Le ghiande sono finite a marzo.

[chiave tasca]
A: Chi ha la chiave {colore}?
B* {chi}, {dove}. E ci dorme sopra.
~~~

- In square brackets, the **subject** and a tag of your own. With one of the game's tags, your dialogue replaces it.
- `A` starts, `B` answers. A single line is someone talking to himself.
- The asterisk marks the line that gives the news away. It is required for `chiave` (key), `cassa` (crate), `segreto` (secret passage), `leva` (lever), `lavoro` (task) and `comando` (commander). The other subjects are `fama` (your reputation), `caduti` (the fallen), `buio` (darkness), `sveglia` (waking up), `ispezione` (inspection), `cambio` (relief) and `ozio` (small talk).
- `{chi}` `{colore}` `{dove}` `{capo}` `{quale}` `{ora}` (who, colour, where, commander, which task, time) become whatever is true at that moment.

Dialogue does not affect your career. Conversations you heard stay on the «Voci» page while the mod is on.

## When something is wrong

A faulty file is skipped and the rest of the mod works. The page says which file and why, and the full list is in `mod/avvisi.txt`:

~~~text
immagini/cemento.png: deve essere 128 x 128
regole.txt, riga 2: «mille» non è un numero (i decimali si scrivono col punto)
mappe/torre.map: riga 41: il nemico è fuori dalla mappa, che è 40 per 32
~~~

If a mod stops a level from starting, the game turns them all off and says so.

If the game closes abruptly while loading mods, the next start can tell from a file, `avvio.txt`, which normally disappears as soon as the title screen is up. It turns off the mod it was reading, or every active one if it had already read them all, and the title screen says which. Once the mod is fixed, turn it back on from its page.

From a terminal, `officina --senza-mod` starts with every mod off.

## Mods and your career

Images, sounds, palettes, maps and dialogue do not affect your career. With changed **rules** you play on a copy instead: experience, achievements and the night in progress go to `profilo-mod.txt` and `notte-mod.txt`, and yours stay as they were. Turn the rules off and they are back. The night's summary names the active mods.

## The three example mods

They are in the game's `data/mod` folder, turned off. Copy and change them freely.

- **Edera** (ivy): six images, brick walls overgrown with ivy.
- **Cinegiornale** (newsreel): seven palettes, everything in black and white.
- **Colpo secco** (clean shot): rules only, deadlier weapons on both sides.

Edera and Cinegiornale are made by [`strumenti/mod059.py`](../strumenti/mod059.py), which shows how to generate images and palettes with Python.

## Publishing a mod

Compress the folder and share it as it is. Use only material that is yours or whose licence allows it. Images copied from the game follow the repository's licence.
