# Wolfenstein 3D Redux: English guide

[Italian project overview](../README.md) · [Download](#download) · [Building](#building) · [The game](#the-game) · [Officina 041 for ECWolf](#officina-041-for-ecwolf) · [License](../LICENSE) · [ECWolf notices](ECWolf-NOTICES.txt)

![Colonel Varn, one of the five commanders](images/050-castellano.png)

**Officina** is a single-player procedural first-person shooter with its own engine. One night, nine floors, three commanders: you go in at 22:00, and castle, bunker, workshops, cisterns and rail yard grow from a seed, with their own keys, secrets and a garrison of people who differ from one another. Slip through the dark with a knife or sweep the corridors with the rotary gun: the garrison learns how you play. Dawn is at six.

It is an independent, unofficial tribute to VGA games for DOS, and to Wolfenstein 3D above all. **You do not need the original game to play**: engine, figures, weapons, levels, sounds and music are in this repository. The in-game text is Italian.

> A night can be played from start to finish, but so far only automatic tests and a simulated player have gone through it. Pace and difficulty still need tuning with games played by hand, and reports are welcome.

## Download

Ready-made packages are on the [releases page](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/releases). The latest is [Officina 0.65.0](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/releases/tag/v0.65.0).

| System | File | How to start |
|---|---|---|
| 64-bit Debian 13 | `officina_0.65.0_amd64.deb` | `sudo apt install ./officina_0.65.0_amd64.deb`, then "Officina" in the games menu |
| 64-bit Linux, other distributions (glibc 2.38 or newer: Ubuntu 24.04, Fedora 39, Arch) | `Officina-0.65.0-linux-x86_64.tar.gz` | extract it and run `./officina`; SDL3 is included |
| 64-bit Windows 10 (1903 or later) and 11 | `Officina-0.65.0-windows-x64.zip` | extract everything and open `officina.exe` |

Each file comes with its SHA-256 checksum. You need a processor from 2009 or later. The Windows program is not signed: if SmartScreen warns you, choose "More info", then "Run anyway". So far it has only been tested under Wine.

Night, career, maps and settings are kept in `~/.local/share/Officina/stanza042` on Linux and in `%APPDATA%\Officina\stanza042` on Windows. `F12` screenshots go to an Officina folder inside Pictures.

A save that can no longer be read is never overwritten: the game renames it to `notte.txt.illeggibile` (or `profilo.txt.illeggibile`), says so on the title screen and starts a new one. Later copies get a number.

![The title screen after a failed start: the mod was turned off and the unreadable night set aside](images/064-avvisi.png)

## Building

You need Git, CMake, Ninja, a C++20 compiler and SDL3 3.2 or later. The tested platform is x86-64 Linux. On Debian 13 the packages are `git cmake ninja-build g++ libsdl3-dev`. Without SDL3 only the tests and the benchmark are built.

~~~sh
git clone https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux.git
cd Wolfenstein-3D-Redux
bash engine/costruisci.sh
engine/build/officina data
~~~

Tests and timings run from the same folder.

~~~sh
engine/build/prove                 # 261 tests, plus `ascolto` for sound: life in the complex, broken files, physics, rules, the Mill, mods, ruins, weapon sections, settings, weapons, generator, cisterns, trains, simulated games, tasks, training, editor, achievements, 256 colours
engine/build/officina-banco data tempi 8
~~~

The packages are rebuilt from a clean git export. For Windows you need [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) and the MinGW archive of [SDL3](https://github.com/libsdl-org/SDL/releases).

~~~sh
strumenti/pacchetti/prepara.sh deb v0.65.0
strumenti/pacchetti/prepara.sh linux v0.65.0
LLVM_MINGW=… SDL3_MINGW=…/x86_64-w64-mingw32 strumenti/pacchetti/prepara.sh windows v0.65.0
~~~

## The game

![The Foundry in the new engine, 960 × 540 in 256 colours](images/043-fonderia.png)

Officina runs on an engine written from scratch in **C++20 and SDL3**, at **960 × 540** in **256 colours**. From the title screen you start a **night of nine floors**, play a single level or open the **map editor**. The in-game text is Italian.

Controls: WASD and mouse, click to fire, `1` `2` `3` or the wheel to switch weapon, `R` reload, `E` use and take (hold it for a task), `V` or right button knife, `Z` or first side button aim the rifle, `G` or middle button grenade, `X` pick up objects and bodies, `click` throws them, `H` heal, `I` inventory, `Space` jump, `Ctrl` crouch, `Shift` walk, `Tab` floor plan, `F2` change look, `F3` timings, `F11` full screen, `F12` screenshot. Everything except `Esc` and the function keys can be changed in the settings.

### Settings

They open from the title and from the pause menu, and every change applies at once. Seven pages: screen, picture, interface, audio, mouse and gamepad, controls, game.

![The screen page, with fill, pixels, monitor and colour](images/058-impostazioni.png)

- **Screen.** The picture fills the window at any size. Keep 16:9, stretch it over the whole screen, or use whole multiples only. Pixels can be even, sharp or soft; there are scanlines, a frame limit, brightness, contrast, colour and shadows.
- **Picture.** Field of view, walking sway, explosion shake and flashes, amount of debris.
- **Interface.** Full, minimal or hidden display; shape, colour and size of the crosshair; prompts, messages and enemy traits switch off one by one. Subtitles are large, small or off.
- **Audio.** Separate volumes for music, effects, ambience, voices and menus, stereo width and room echo.
- **Game.** Speed of the whole game from 50 to 200%, leaving the mouse untouched; walk or run by default, hold or toggle aim, automatic reload, pause in the background.
- **Controls.** Twenty-five actions, each with two keyboard or mouse keys and one gamepad button. A key does one thing only: if it was taken it moves to the new action, and the game says which one was left without. Prompts and lessons show the keys you chose.

![The controls page, with two keys and a gamepad button for each action](images/058-comandi.png)

### Mods

![The Foundry with the Edera mod, its brick walls overgrown](images/059-edera.png)

A mod is a folder with PNG images, WAV sounds, palettes, editor maps and two text files: one with weapon, enemy, environment, physics and garrison life values, one with the soldiers' dialogue. Nothing to compile, and it contains no code.

- **The Mod page**, from the title, turns them on, orders them, creates a starter one, and shows and copies the game's materials.
- **A faulty file stops nothing.** It is skipped, and the page says which one and why, with the line number.
- **If the game crashes while loading a mod**, the next start turns it off and says which one it was. The same goes for a map of yours.
- **Your career stays honest.** With changed rules you play on a copy.
- **Three examples included:** Edera, the black and white Cinegiornale, and Colpo secco with deadlier weapons.

![The mod page](images/059-mod.png)

The guide is in [MODDING.md](MODDING.md), with every name and limit.

### The first night

![The guardroom of the training floor, with the lesson card at top left](images/055-lezione.png)

New players find **La prima notte** (The first night) at the top of the menu: a hand-written outpost with nine rooms and eighteen short lessons, one at a time. A card says what to do and draws the right keys, for keyboard or gamepad. A lesson is passed when the action really succeeds.

- **What it teaches.** Aiming, active reload, healing, choosing from a crate, staying in the dark, striking from behind, moving a body, throwing a grenade, carrying out a task, blowing a door open with the shotgun.
- **It is optional.** You can walk on at any time: whatever you leave behind is marked as skipped, and the list at the end reminds you of its keys.
- **If you fall you resume from the room you were in.** The rooms you have already passed stay empty.
- **Nothing counts.** No experience, achievements or statistics. It stays in the menu for a refresher.

![The eighteen lessons at the end, with the keys of those skipped](images/055-quaderno.png)

### A night in the complex

![The night map: three districts, branching routes and a commander at the end of each](images/050-notte.png)

You go in at 22:00 and dawn breaks at 06:00. In between lie nine floors in three districts, drawn from five: castle, bunker, workshops, cisterns and rail yard. Branching routes join them. Before choosing a floor you see its character, size, garrison strength, likely finds and the task that awaits you.

- **Six kinds of floor.** Garrison, arsenal, ward, vault, blackout and command differ in enemies, loot and light.
- **The clock.** A small floor costs half an hour, a large one more than an hour. Resting restores health and costs 45 minutes. After dawn the garrison goes up a rank.
- **A fall does not end the night.** You return to the last stop, lose half an hour and choose whether to retry, shop or take another route. The commander keeps some of the wounds.
- **The officer who saw you.** If he survives he finds you again on the next floor, promoted and with the same temperament.
- **Resume at any time.** The night saves itself at every stop.

#### Reporting a game

When the night is over, **Copia il riepilogo** (Copy the summary), or `C` on the map during a stop, puts a short text on the clipboard to paste wherever you like. It lists the seed, handicap and level, then for each floor the time, grade, enemies, accuracy, damage taken and from whom, health and task. It contains no names or computer details, and the game sends it to nobody. Pasted into an [issue](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/issues) with a couple of lines of impressions, it helps tune the difficulty.

At the end of each district the goods lift only moves once the commander is down. Each has a gesture that gives warning and a moment when he is exposed.

| Colonel Varn, the Castellan | Doctor Raske, the Head Physician |
|---|---|
| ![The Castellan with his two rotary guns](images/050-castellano.png) | ![The Head Physician among the vapours of his vials](images/050-primario.png) |
| Sweeps the hall with two rotary guns, then has to let them cool. The armour holds until it breaks open. | Keeps his distance, throws vials of poisonous vapour and wakes his subjects. |

| Master Grell, the Founder | Commodore Sund, the Diver |
|---|---|
| ![The Founder among the foundry vents](images/050-fonditore.png) | ![The Diver in his flooded basin](images/056-palombaro.png) |
| Lobs grenades. Up close he slams a hammer, which you avoid by jumping. | Fires harpoons and, once wounded, opens the sluices. He drives his harpoon into the water and the discharge hits anyone standing in it. The helmet deflects shots, the air tanks on his back do not. |

| Kehr, the Stationmaster |
|---|
| ![The Stationmaster with his lantern while the train crosses the hall](images/057-capostazione.png) |
| Shoots, throws lanterns that set fires, and blows his whistle: the train comes at once. The rails are just as dangerous to him, and if the train hits him he stays exposed for a long time. |

### The Cisterns

![A flooded cistern with its walkway, buoy and boat](images/056-cisterna.png)

More than one night in two, one of the districts is the Cisterns: basins among pillars, walkways, pump rooms and channels along the corridors.

- **The water rises and falls.** There is a single level for the whole floor. A red handwheel stops or restarts the pumps, and the water takes about half a minute to follow. Cut the power and the pumps stop, so it rises anyway.
- **Being in it.** You move slowly and make noise. Crouching makes you harder to see, and nobody finds a body lying under water. Fire goes out, boats and buoys float.
- **Bare cables.** They sizzle, then discharge: anyone in the water nearby is shocked, garrison included. On dry ground, or with the power off, nothing happens.

| Pumps running: the bottom almost dry | The pump room and its handwheel |
|---|---|
| ![The basin at low water](images/056-asciutta.png) | ![The pump handwheel and a pump](images/056-pompe.png) |

### The Rail Yard

![A train crosses the station between the platforms](images/057-treno.png)

Three nights out of four, one of the districts is the Rail Yard (Scalo): stations with platforms, engine sheds, tunnels into the dark, clocks stuck just before midnight and departure boards.

- **Trains run on their own.** The signal turns red, the bell rings and three seconds later the train arrives. It runs over anyone on the rails, you included, and sweeps away whatever you left there.
- **The garrison knows them.** Anyone awake steps aside. Sleepers and mutants do not. Anyone taking aim is slower to react.
- **While it passes.** It blocks the view, stops bullets and covers noise: the moment to shoot unheard or to cross the hall.
- **The signal.** A wall lever closes the line or opens it again. Opening it calls the train.

| The engine comes out of the tunnel | The signal lever |
|---|---|
| ![The engine with its lamps lit](images/057-arrivo.png) | ![The signal lever in an engine shed](images/057-segnale.png) |

### Tasks

![Holding E pulls the valves out of the radio](images/053-radio.png)

Each of the six floors without a commander has a job to do. It is optional: the goods lift moves either way. But each one changes the next floor, and the night map tells you beforehand which task lies on each route and what comes of it.

| Task | How | The next floor |
|---|---|---|
| Silence the radio | Pull the valves, or smash it | Nobody calls for help, and your reputation counts half |
| The papers in the strongbox | Listen for the clicks. An officer has the combination in his pocket. Explosives open it but burn the papers | The floor plan is complete, secret passages included |
| Blow up the depot | Find the charge, place it, and you have thirty seconds. A grenade will not wait | One man in five is missing, and nobody has grenades |
| The prisoner | Cut the ropes | He heals you, and every route is open at the next fork |
| The dispatch | An officer carries it. If he finds you out and you give him time, he burns it | The officers are elsewhere, plain guards take their place |
| Stop the generators | Shut the fuel on each engine, or smash it. Once all are silent the magnetic doors release | Nearly all the lamps are out |
| Destroy the cultures | Drain the cylinders, or break them from afar: the vapour is poisonous | The mutants sleep on their feet, and everyone else hears half as far |

- **Quietly or quickly.** You hold `E`, and taking a hit interrupts you. Smashing things is faster, but people hear it.
- **Found by ear.** The radio crackles, the engine thumps, the cylinder gurgles, the prisoner knocks. The mark appears on the floor plan once you have seen them.
- **In single levels too.** Pick the task from the menu, leave it to chance or turn it off; the benefit carries over to the next level.
- **In the editor too.** Task objects have a family of their own, and you can put the dispatch or the combination in an officer’s pocket.

| The fuse is burning | The prisoner | The cultures |
|---|---|---|
| ![Thirty seconds to get away from the depot, with a guard still standing](images/053-miccia.png) | ![Holding E cuts the prisoner’s ropes](images/053-prigioniero.png) | ![A cylinder’s drain is opened by hand, almost in silence](images/053-colture.png) |

![Six task objects, as you find them above and once the job is done below](images/053-oggetti.png)

The simulated player went through the same 180 nights twice, 60 in each style. With the tasks a night takes about two minutes longer and he falls as often as before, 0.6 times on average: the benefit pays for the risk without giving the night away. All 360 reach the end.

### Who you are facing

Every enemy gets a **temperament** and seven traits from the seed: courage, fury, caution, discipline, insight, sight and aim. The class sets the limits. A guard can be brave, but not as brave as an SS trooper; a mutant knows no caution.

| Temperament | What he does |
|---|---|
| Spavaldo (bold) | comes at you, above all while you reload |
| Cauto (cautious) | fires from corners and keeps his distance |
| Ligio (dutiful) | follows orders; lost without an officer |
| Nervoso (nervous) | hears everything, shoots badly, may run |
| Cacciatore (hunter) | works out where you are going, circles you and does not call out |
| Vendicativo (vengeful) | loses all judgement when a comrade falls |
| Freddo (cold) | waits at the doorway with his weapon levelled |
| Svogliato (idle) | hardly looks and soon gives up the search |

- **Watch and learn.** Keep someone in your sights for a moment and you read his name and temperament. Recognising it earns experience.
- **The garrison learns too.** Camp behind the same corner and you get flanked and shelled with grenades. Rush in and someone will be waiting. Your reputation carries over between floors and appears on the map under «Di te si dice».

### Life in the complex

![Two soldiers sitting at the same table, and two more further back](images/065-mensa.png)

The garrison has a night to get through. Everyone gets hungry, sleepy and cold, wants a smoke or some company, and temperament decides how soon he gives in: the idle one sits down often, the dutiful one stays at his post. When you arrive, about half of them are already busy with something else.

- **Twelve activities.** They eat and rest where there is a table, sleep where there is a bunk, warm up at the stove, drink, wash, write, mend valves, smoke against a wall, talk. Officers make inspections and wake sleepers; whoever has finished his rounds looks for someone to relieve him.
- **A busy man sees and hears less**, and needs a moment to get up. A sleeper sees nothing, but noise wakes him.
- **Lamps.** A lamp switched off by hand does not go unnoticed: someone comes to light it again, alone. The second time he realises it was not the wind.

| Asleep | At the papers |
|---|---|
| ![A soldier asleep in his bunk, boots on the floor](images/065-branda.png) | ![An officer bent over a table](images/065-carte.png) |

**Voices.** When they do not know you are there, they talk. From afar it is a murmur; within nine steps, counting doors and walls, you make out the words and the subtitles appear. The dialogue is in Italian.

![Two guards talking by a table, with subtitles](images/065-voci.png)

- **One hundred and four conversations.** Almost half are small talk. The rest depend on what is going on: who is missing, the light that went out, the way you play.
- **Some say something true**: who carries the key and where he is, where to find a crate, a passage, the lever, the floor's task, the commander's weak spot. The news is marked on your floor plan until it is no longer needed.
- **The «Voci» page of the dossier** keeps the ones you heard to the end. Those you do not know yet come up first.

![The Voci page of the dossier, with conversations sorted by subject](images/065-fascicolo.png)

A mod can set how many get distracted, how much they talk and how much they sleep, and another can add dialogue. Over 60 simulated floors with the same seeds, the automatic player wins 49 with garrison life and 45 without: a gap that may be mere chance.

### What a shot leaves behind

![The same shot on iron, wood, shutter, brick, vase, lamp, barrel and pans](images/050-effetti.png)

- **Sixteen materials.** Stone, brick, wood, iron, glass, cloth, earthenware, water, wine and more each have their own puff, splinters, mark and sound.
- **Furniture breaks.** A vase shatters, a barrel spills wine, a pipe vents steam. A broken lamp really goes out: the room stays dark and guards see you less.
- **Bodies react.** Blood reaches the wall behind, shots push, and a blast moves even the fallen.
- **Each weapon has its own muzzle flash** and lights the room with its own strength. Grenades leave scorch marks and smoke.

### What breaks

![A breach blown through a brick wall, with the dining room beyond](images/060-varco.png)

- **Walls give way.** Explosions break through a thin wall between two rooms: it sheds its plaster first, then opens. The breach is real: you walk, see and shoot through it, light comes in, and enemies use it too. The outer walls, iron, earth banks and whatever holds up a door or a control always stand.
- **Material matters.** Wood goes first, then plaster, brick, concrete and stone. Bullets wear wood away and do little to masonry.
- **Collapses.** A column falls in stone sections, away from the blow, and can bring down another. A door torn off its frame hurts anyone beside it, you included. A chandelier comes loose and falls on whoever is below.
- **Crates.** Tall ones become low, low ones vanish. Now and then there is something inside.
- **Furniture.** It dents, chips and leaves a stump, depending on how hard you hit it.

![An overturned table used as cover; the drum behind it is leaking fuel oil](images/060-riparo.png)

- **`E` handles things.** It overturns tables and benches, which protect anyone crouching behind them, and stands them up again; switches off a lamp; rings the bell, which draws whoever hears it; topples a suit of armour onto someone; and lets you drink at a washbasin.
- **`X` picks things up.** Light objects are carried, heavy ones dragged. Click to throw or shove them: they hurt whoever they hit, and vases shatter.
- **Fuel oil.** A punctured drum leaves a pool. One flame is enough, and the fire runs back to the drum.
- **The bill.** The register counts walls, columns, crates, doors, throws and damage in marks.

![The pool of fuel oil burning beside the drum](images/060-nafta.png)

### What falls

![A column broken into sections leaning over two tables](images/064-colonna.png)

An engine written for the game moves everything that is not fixed to the floor: twenty-two objects, the chandeliers and the pieces of whatever breaks, each with its own weight, centre of gravity and friction.

- **Walk to push.** A small crate slides away, a sixty-kilo drum resists. Running pushes harder.
- **It rolls.** A drum on its side gathers speed and runs down whoever it meets, one after another. You too.
- **It stacks.** Generated levels hold stacks of small crates. Take the bottom one away and the rest comes down.
- **Rubble stays.** Bricks, planks, sheet metal and stones fly, bounce, settle on the floor and take off again with the next blast. Up to 160 stay on the ground.
- **It floats or sinks.** In the Cisterns barrels and drums come to the surface; suits of armour do not.
- **It makes noise.** Every impact sounds according to material and force, and whoever is near hears it.
- **The same seed gives the same collapse.** The calculation runs in fixed steps: repeat the same actions and everything falls the same way.

![After a blast: planks in the air, the drum rolling, glass from the chandelier](images/064-pezzi.png)

### Levels from a seed

![Four rooms from generated levels, repository assets only](images/046-livelli.png)

The same seed always gives the same level, on Linux and on Windows alike. Choose a size (small, medium, large) and a district: **Castello** (castle), **Bunker**, **Officine** (works), **Cisterne** (cisterns) or **Scalo** (rail yard), each with its own materials, typical rooms and palette.

- **Mission.** Two to four locks per level: gold key, silver key, portcullis with a lever, magnetic door with an electrical panel. None can be bypassed. Loops, shortcuts and secret passages keep the route from being a single line.
- **Rooms with a purpose.** Eighteen kinds, from refectory to pump room, with vaults, columns, pits, galleries and courtyards. Furniture comes in recognisable groups.
- **Never deserted.** An independent checker rereads every level and rejects bare rooms, empty stretches, dead ends without a reward, unlit rooms and ammunition shortages.
- **Doses.** Enemies, elites, dogs, ammunition, care, treasure, crates, lights and locks can be set before generating, from none to triple.
- **Plan and summary.** `Tab` shows what you have seen, with doors coloured by lock. The exit screen gives the share of enemies, secrets and treasure.

![Floor plan of seed 77, Bunker district](images/046-pianta.png)

| Check | Result |
|---|---|
| 1,420 seeds checked (300 small, 1,000 medium, 120 large) | all valid, 1.3–1.4 attempts on average |
| Average medium level | 39 rooms and corridors, 468 objects of 46 kinds, 42 enemies, 4 crates |
| A further 500 Cisterns seeds and 500 Rail Yard seeds (100 small, 300 medium, 100 large) | all valid, 1.3–1.4 attempts on average |
| 704 games by a simulated player | 583 won, 121 lost, none stuck |

The simulated player is there to find dead stops. Pace and difficulty still need manual play.

~~~sh
engine/build/officina --aiuto                               # help
engine/build/officina data --genera 77 --grandezza 2 --quartiere bunker --incarico radio
engine/build/officina-genera scrivi 77 level.map 2          # write: seed, file, size 1 to 3
engine/build/officina-genera lotto 1 100 2                  # batch: check a hundred seeds
engine/build/officina-genera gioca 1 20 2                   # play: simulate twenty levels
engine/build/officina-genera gioca 1 20 2 -1 1              # the same levels, quietly; 2 for assault
engine/build/officina-genera notte 1 4                      # night: simulate four whole nights
engine/build/officina-genera notte 1 3 2 10                 # three ten-night assault careers, with the achievements reached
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
- **Six attachments.** Long magazine, stock, sight, silencer, heavy barrel, tuned spring. Fit them from the inventory, and they show on the weapon.
- **Enemies show what they carry.** The key hangs from the officer's belt. Weapons, magazines, serums, medals and the area map drop to the floor.
- **Treasure is money.** At the exit a shop sells weapons, attachments, ammunition and care, and buys the weapon you give up.
- **Never empty-handed.** Essential ammunition does not depend on rarity, and every level starts with at least 72 short rounds. If you carry a weapon with its own ammunition, you find some for that too.

| Inventory | The shop |
|---|---|
| ![Inventory with pistol, submachine gun and shotgun, and six pockets](images/047-inventario.png) | ![Shop between levels](images/047-bottega.png) |

![A guard with the gold key on the belt](images/047-chiave.png)

### The arsenal

![The eight weapons in hand: P38, MP40, K98 and rotary gun; shotgun, crossbow, flare pistol and flamethrower](images/054-armi.png)

The four special weapons turn up in crates, on the floor and in the shop, always with something to fire. Each has its own ammunition.

- **Doppietta (double-barrelled shotgun).** Nine pellets a shot, two shots. Up close it knocks people down, at ten cells it only makes noise. Fired at an unlocked door it throws it open into whoever stands behind.
- **Balestra (crossbow).** Nobody hears it. The bolt takes its time and drops, so aim higher at a distance. You can often take it back from where it stuck.
- **Pistola lanciarazzi (flare pistol).** It blinds anyone looking for two and a half seconds, burns for twelve where it lands, sets wood on fire and draws people in.
- **Lanciafiamme (flamethrower).** It reaches four cells. A burning man runs and can set light to the one beside him. Flames stay on the floor, wood feeds them, barrels go up, and you get burnt too.

| The fire stays | The shotgun |
|---|---|
| ![Flames on the floor and on an enemy after a burst](images/054-fuoco.png) | ![The shotgun’s muzzle flash lights the corridor](images/054-doppietta.png) |
| **The crossbow is drawn by hand** | **The flare lights the hall** |
| ![Halfway through reloading the crossbow, with the active reload bar](images/054-balestra.png) | ![The red flare lights the enemies and leaves a trail of smoke](images/054-lanciarazzi.png) |

**Attachments show.** Sight, silencer, long magazine, stock, heavy barrel and spring appear on the weapon in all 34 possible combinations, and stay in place while you reload.

![The eight weapons with attachments and the parade finish](images/054-pezzi.png)

**Familiarity.** It lasts from one night to the next and grows with the enemies you bring down with that weapon. See it in the dossier, under «Armi».

| Rank | Enemies | What it gives |
|---|---:|---|
| Conosciuta (known) | 10 | reload one twentieth faster |
| Di casa (at home) | 40 | aim one tenth steadier, and the night can start with that weapon |
| Compagna (companion) | 120 | one twentieth more damage |
| Parte della mano (part of the hand) | 300 | the sweet spot of the active reload lasts a third longer |

Each rank also opens a finish: blued, nickel-plated, trench or parade. They only change the look.

![The weapons page: the nickel-plated crossbow, its figures and its familiarity](images/054-foglio.png)

#### No two weapons alike

![Eight MP40s from eight seeds, with different sections, paint, wear and notches](images/061-mitra.png)

Every weapon you find, buy or pick up from someone grows from a single number, and that number says everything about it.

- **Five sections.** Barrel, receiver, grip, sights and feed. Besides the standard ones, gunsmiths make thirteen for each weapon, 104 in all: finned barrels, flash cones, string-wrapped grips, ladder sights, drums. They show in your hands during every gesture, and each one gives something and takes something else away.
- **Rarity is distance from the standard model.** A Comune is usually standard; a Cimelio changes three or four sections. The differences are small and balance out: at equal rarity, no weapon in the tests performs more than a quarter better than the standard one.
- **Six makers.** Grell hits hard and reloads slowly, Raske is precise and nervous, Varn is light and short-ranged. Each has its own metals and woods.
- **A history you can see.** Camouflage paint, rust, painted bands, bare metal where hands wear it down. Every five enemies felled with that very weapon add a notch, up to eight.
- **Name and serial number.** "MP40 da torre, Grell e Figli 4417b". Inventory, shop and label show that very weapon and what each section does.
- **The catalogue.** In the dossier, under "Armi" (weapons), `E` opens the thirteen sections of each weapon: those you have held are in colour. The most faithful weapon, the one with most enemies felled, is remembered; if it is of your preferred model, the night starts with that very one.

| In the inventory | The catalogue |
|---|---|
| ![Three non-standard weapons in the inventory, with maker, serial number and sections](images/061-inventario.png) | ![The catalogue of MP40 sections](images/061-catalogo.png) |

An attachment takes the place of the section it covers: the silencer replaces the barrel section, the scope the sights. Nights saved by earlier versions still load, and their weapons stay standard.

#### The K98 scope

With the "Mirino" part fitted, the rifle comes up to the eye: 2.5, 4 or 6 times magnification, changed with the wheel. Shots land much tighter, but your hands sway: `Shift` holds your breath for four seconds, then you are winded. Crouching and standing still help. Without the part you aim over the iron sights, with only slight magnification.

The right button stays the knife even while aiming. If you would rather aim with it, choose "breve o lungo" (short or long) in the settings: a tap strikes, holding it takes aim.

![A guard seen at four times magnification through the K98 scope](images/058-cannocchiale.png)

### Career, clothing and relics

![The report at the end of a floor](images/051-pagella.png)

Every floor ends with a grade from D to S, weighing discovery, craft, skin and time. The grade multiplies experience.

- **Forty levels and ten ranks.** Each level gives one point to spend on **25 skills** in five branches: marksman, shadow, grit, demolition and trader. The last entry of each branch changes a rule: crouching, for instance, becomes completely silent. Points can be taken back and spent again.
- **Clothing.** Jacket, boots, belt and charm: sixteen items and eight unique pieces, with perks that grow with rarity. They last one night.
- **Thirty relics in six sets.** They stay in your collection for good. A complete set gives a permanent advantage.
- **Seven levels of rigour.** Winning a night opens the next: a stronger garrison, weaker healing, falls that cost an hour.
- **Dossier.** Rank, skills, weapons, collection, 88 statistics, achievements and the ten best nights can be read from the title screen and between floors.

| Skills | Collection |
|---|---|
| ![Twenty-five skills in five branches](images/051-perizie.png) | ![Thirty relics in six sets](images/051-raccolta.png) |

### The Mill

![The hall of the Mill, with the millstone, the table and the stove](images/062-sala.png)

When the night is over you go home: an abandoned mill in the woods, to walk around in first person. It starts as one hall, one table and seven ruined rooms. The title entry is «Il Mulino», and you leave for the next night from there.

- **House marks.** A tenth of your money comes back from the night, plus a hundred marks per floor. Leave halfway and you get half. They rebuild the rooms, three jobs each.
- **Weapons stay.** Those you carry at the end go on the rack, notches included, unless they are standard issue. One can leave with you: it costs marks, and it is lost if you abandon the night.
- **Gunsmith's bench.** Take parts off one weapon and fit them to another.
- **Shooting range.** Thirty seconds and endless rounds: still targets, then moving, then popping up. Each weapon keeps its own record.
- **Radio.** Twelve contracts, a few at a time: out by four o'clock, sixty silent kills, no submachine gun. Missing one costs nothing.
- **Pantry, trophies, dormitory.** Parcels to take along, your relics on show, beds for the people you freed.
- **Six residents.** They arrive as you free prisoners, if there is a bed, and each changes one house rule. Bruno the mason makes jobs cheaper; Nora the guide saves the weapon in your hands if you retreat.
- **The night of the day.** Seed and rigour come from the date, the same for everyone and with no network. You leave with the usual kit, and the first one you finish counts.
- **The look is yours.** Twelve walls, six floors and six lights, room by room, and six corners to furnish.

![Bruno the mason in the courtyard: "A wall is honest: it holds or it does not"](images/062-bruno.png)

| A ruined room | The rack |
|---|---|
| ![A ruined room, with rubble on the floor and the price of the job](images/062-rovina.png) | ![Six weapons brought home, on the shelves](images/062-rastrelliera.png) |

| The range | Jobs and look |
|---|---|
| ![The range, with the targets at the end of the channel](images/062-poligono.png) | ![The jobs page, with the hall to furnish](images/062-lavori.png) |

The Mill gives choices, not power: no extra health or damage. Six simulated twenty-night careers finish it between the fourteenth and the eighteenth night.

### Achievements

![The achievements page: two of eight reached in the Pesi e cadute (weights and falls) chapter](images/052-obiettivi.png)

One hundred and sixty-eight achievements in twenty-one chapters: the night, the commanders, shadow, assault, weapons, materials, secrets and treasure, collection, wardrobe, rigour, craft, tasks, arsenal, cisterns, rail yard, ruins, gunsmiths, the Mill, weights and falls, voices and shifts, and editor. You can finish a floor without firing a shot, blow up four barrels, drag a body into the dark or dress in nothing but heirlooms.

- **Four metals.** Iron, bronze, silver and gold show how hard each one is, and each metal has its own frame. Nineteen are iron and come almost at once, twenty-seven are gold.
- **Twenty-two are hidden.** The page shows a padlock until you reach them.
- **Notice.** It slides in from the side, away from the crosshair and the messages, with its own sound; the gold one is longer. When several arrive together they appear one at a time.
- **Page.** Open the dossier and go to «Obiettivi»; up and down choose the chapter. It shows date, metal and progress.
- **What counts.** The night and generated levels with normal doses. Tests started from the editor, levels with altered doses, the Foundry and the Districts do not count. A map you drew, played from «Un livello solo», counts only towards the editor chapter.
- **Existing profiles.** They still load. Whatever your statistics already prove is recognised at the first start.

![The notice of an achievement during a fight](images/052-avviso.png)

![The icons of the one hundred and forty-six visible achievements and the padlock of the hidden ones](images/052-icone.png)

Nine careers of the simulated player, nine nights each: 28 to 42 achievements after the first night, 74 to 81 after the ninth, 95 different ones in all. The others ask for stealth, secrets, rigours or the editor, which it does not use: for each of them an automatic test builds the situation that earns it and the one that just misses.

### The map editor

![The editor with the panel that generates a map from a seed and doses](images/051-editor.png)

It opens from the title screen and works on the same maps the generator writes. Start from an empty hall, or generate a level from a seed and change it.

- **Eleven tools.** Select, room, wall, passages, controls, surfaces, heights, objects, enemies, lights and start. Every action can be undone and redone.
- **Copy and turn.** An area can be copied, turned by a quarter, mirrored and pasted with everything inside.
- **Fill.** Draw the walls and leave furniture, lights, enemies and loot to the generator, in one room or the whole map.
- **Water.** Switch it on in the «Mappa» panel and set its two levels; the controls include the pumps, the objects include boats, buoys and cables.
- **Rails.** A rail floor from wall to wall, at least four cells long, is already a line with trains on it. The «Mappa» panel sets how often they run; the controls include the signal, the objects include signal lights, bells and buffers.
- **Check.** It tells you whether the map can be finished, what is missing and where.
- **Try.** `F5` plays it at once, `Shift F5` starts from under the mouse, `F6` walks through it without enemies. Then you return to the editor.

![The heights tool, with ledges, stairs, columns, vaults and walkways](images/051-editor-quote.png)

Maps are text files in `~/.local/share/Officina/stanza042/mappe/`. They appear under «Un livello solo» (single level), where they give a quarter of the experience and no relics.

### Combat

![A German shepherd leaps while a guard takes aim](images/048-cane.png)

The weapon you carry decides how you play. With a silenced P38 you move through the dark and take enemies one at a time from behind. With the rotary gun you keep a whole squad's heads down.

| Weapon | What it is for | What it costs |
|---|---|---|
| P38 | accurate, can be silenced | one shot at a time |
| MP40 | controls a room, quick to reload | low damage, spreading shots |
| K98 | long range, goes through wooden crates | five rounds, slow reload |
| Rotary gun | pins down anyone in cover | slows you, spins up before firing, very long reload |
| Shotgun | knocks people down up close, throws doors open | two shots, useless at a distance |
| Crossbow | kills silently from afar | one bolt at a time, and it drops |
| Flare pistol | blinds, lights up, sets fires | does little damage, one flare at a time |
| Flamethrower | holds a passage, burns groups | four cells, slows you, and fire has no friends |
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

One hundred and eighty nights given to the simulated player, Cisterns and Rail Yard included: all finished, 173 of them before dawn, 112 without a fall.

The same player tackles the same levels in two ways. Averages over games won, 80 medium levels per style:

| | Quiet, P38 | Assault, rotary gun |
|---|---:|---:|
| Won | 78 of 80 | 59 of 80 |
| Alarms | 7.6 | 14.8 |
| Silent kills | 2.2 | 0 |
| Rounds fired | 76 | 180 |
| Enemies disarmed | 1.5 | 5.4 |

### Hand-written maps and assets

**The first night.** `python3 strumenti/addestramento055.py` rewrites `data/mappe/addestramento.map`; the lessons live in `engine/nucleo/src/lezioni.cpp`. `engine/build/officina data --scuola 1` opens it directly.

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

**Commanders, effects, relics and the night view** are original too: `capi050.py`, `effetti050.py`, `reperti051.py` and `notte050.py` in `strumenti/` each rewrite their own pack in `data/serie/`.

**Cisterns and Rail Yard.** Each new district has its own pack with surfaces, furnishings, commander and palette: `cisterne056.py` and `scalo057.py` in `strumenti/`. Trains, signals and bells are models captured from 16 angles like the other furnishings; `python3 strumenti/scalo057.py foglio test.png` draws their sheet.

**Task objects.** Radio, strongbox, depot, prisoner, generator, cylinder, charge, dispatch and combination, 21 figures counting states and movement, from 16 angles, live in `strumenti/incarichi053.hpp`. `python3 strumenti/incarichi053.py` rewrites `data/serie/incarichi.pak`, `python3 strumenti/suoni042.py incarichi` the eight sounds.

**Weapon sounds.** The gunshots come from real recordings: for each shot `strumenti/spari063.py` joins the close take and the tail recorded further away, giving three to five takes per weapon. The game never plays the same take twice in a row. Every enemy fires with their own weapon, and from afar you hear the distant take. Magazines, bolts and shells sound when the figure makes the gesture (`engine/app/gesti.hpp`), and the room you are in adds its echo. The libraries, all CC0, are listed in [CREDITI-SPARI.txt](../data/suoni/CREDITI-SPARI.txt) with the weapons recorded: there is no P38, MP40 or K98 among them, so weapons of the same or a similar calibre stand in. The crossbow is real, from the shot to the nut. The bolt hitting its target, the flamethrower jet and the rocket's flare are still synthesized.

![The sound of the Kar98k in 0.62.0 and 0.63.0: two shots and the reload](images/063-onde.png)

**Ruins.** Broken wall sections, breach edges, fuel oil pools, overturned tables and the torn-off door come from `strumenti/rovine060.py` and `rovine060.hpp`, which rewrite `data/serie/rovine.pak`; `python3 strumenti/suoni042.py rovine` rebuilds the three sounds. The engine derives the damaged stages of furniture from the intact pictures.

**Things that fall and roll.** A sprite only has upright views. For a drum on its side or a plank in the air the engine draws a point cloud on the spot, taken from the same models with the same colours: 34 solids in `data/serie/solidi.pnt`, rewritten by `python3 strumenti/fisica064.py`. The rigid bodies are in `engine/nucleo/src/fisica.cpp`, their link to the game in `corpi.cpp`.

**The Mill.** Ten surfaces drawn for the house (limewash, timber frame, boards, fieldstone, brick, wallpaper, plank floor, brick floor, loft ceiling, house door) are in `strumenti/pareti062.py`; residents, millstone, shelves and targets in `strumenti/rifugio062.hpp`. `python3 strumenti/rifugio062.py` rewrites `data/serie/rifugio.pak`. The map editor offers the surfaces too. `engine/build/officina <folder> --mostra casa --dove 20.6,12.6,205` opens the house at an exact spot: x, y and degrees.

**Life in the complex.** The 27 new poses for guard, SS and officer, the occupied bunk, the tables with a single chair and the curled-up dog are in `strumenti/vita065.cpp`, `.hpp` and `vita065_arredi.cpp`. `python3 strumenti/vita065.py` rewrites `data/serie/vita.pak`; with `foglio test.png guardia mangia0 fuma0` it draws only the listed poses. Dialogue is in `data/voci.txt`. `python3 strumenti/suoni042.py vita` rebuilds the murmur, snoring, coughs, cutlery, match and page.

**Achievement icons.** One hundred and sixty-eight emblems and a padlock, modelled in `strumenti/obiettivi052.hpp` and rendered twice: at 48 pixels for the notice and at 96 for the page. `python3 strumenti/obiettivi052.py` rewrites `data/serie/obiettivi.pak`; `python3 strumenti/obiettivi052.py foglio test.png 96 0 1 2` draws only the listed icons. `python3 strumenti/suoni042.py obiettivi` rebuilds the two notice sounds; `riposo` rebuilds the one for resting on the night map.

The first four weapons, the knife and the grenade are original models rendered by `strumenti/arma043.cpp`. The four new ones, and the attachments on all eight, live in `strumenti/arsenale054.hpp`, the objects on the floor in `terra054.hpp`, flashes, flames and finishes in `fuoco054.py`. `python3 strumenti/arsenale054.py` renders whatever has changed and rewrites `data/serie/arsenale.pak`; `python3 strumenti/suoni042.py arsenale` rebuilds the bolt impact and the fire sounds. The 104 weapon sections, and the layer that says where scratches, paint and notches fall, live in `strumenti/fogge061.hpp`, material colours in `fogge061.py`: `python3 strumenti/fogge061.py` renders whatever is missing (about 20 minutes the first time) and rewrites `data/serie/fogge.pak`. The engine assembles each picture at run time; `engine/build/officina-banco data fogge <folder> [seed]` photographs eight specimens of each weapon. A full rebuild of the weapons takes several minutes. If you own Wolfenstein 3D, `python3 strumenti/serie042.py classica` redraws the 1992 guard at four times the resolution from your own `VSWAP.WL6` (in `pre_assets/Wolf3D/WOLF3D/WOLF3D/`) and writes it to `data/locale/`, which is never committed. It needs Python with NumPy, SciPy and Pillow, plus the game palette in `.re/run/lab/gamepal.dac`.

## Officina 041 for ECWolf

Release **041** is the first version of Officina, built on [ECWolf](https://github.com/ECWolfEngine/ECWolf) and kept here as the reference. It is a three-floor industrial expedition built around a deterministic generator, native ECWolf combat and indexed VGA art. The repository ships source and illustrated documentation. Commercial game data and generated game packages stay on your machine.

### Start with the map

Node.js 26 is sufficient. There is no npm install step. Run from the repository root.

~~~sh
node 005-generatore/genera.mjs --seed 42 --out .re/demo42
node 005-generatore/valida.mjs .re/demo42/mappa.json
(cd 005-generatore && node --test)
node strumenti/verifica-005.mjs
(cd 004-vga && node test/run.mjs)
~~~

Open the resulting SVG in any browser. Open [the VGA lab](../004-vga/index.html) from disk to experiment with the software renderer. Its default scene uses synthetic data. The **Pianta** tab accepts the generated JSON. The lab tests its own renderer and does not launch ECWolf.

### Native target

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

### Playing

WASD moves and the mouse turns. Left click fires, R reloads and E interacts. Tap for a normal sliding door, panel, lever or supplies. Hold for a service door, crate or valve. Turning away cancels a pending interaction. Damaged doors and crates take less effort. A live valve takes longer to close. Use I for inventory, J for objectives, P for progression and G for achievements.

Find the gold key, activate the boiler, reach the pump for the silver key and find the exit. A hidden branch offers an optional reward. A seed fixes the generated layout. Combat outcomes still depend on timing, enemies and player choices.

### Checks and troubleshooting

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
