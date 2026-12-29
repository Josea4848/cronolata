# CRONOLATA

A first-person 3D puzzle game. One place only, Aurora Station, seen in four eras.
You find a biscuit tin with a green screen that jumps through time. What is missing in one
era is in another, and what you change in the past shows up in the future.

<p align="center">
  <a href="https://github.com/Josea4848/cronolata/releases/latest/download/Cronolata-Setup.exe"><img src="imagens/baixar-windows.png" width="326" alt="Download for Windows: installer, Windows 10 and 11, 64-bit"></a>
  <a href="https://github.com/Josea4848/cronolata/releases/latest/download/Cronolata-x86_64.AppImage"><img src="imagens/baixar-linux.png" width="326" alt="Download for Linux: AppImage, 64-bit, no install"></a>
</p>

You need a graphics card with OpenGL 4.5. On a slow computer, turn on Settings > Graphics > [Performance mode](#settings).

- **Windows:** open the installer, choose the folder and whether you want an icon on the desktop. The installer has no paid
  signature, so Windows may show a blue notice: choose **More info** and then **Run anyway**.
- **Linux:** allow the file to run as a program (in its properties, or with `chmod +x Cronolata-x86_64.AppImage`) and open it.
  Nothing is installed.

All versions are in [Releases](https://github.com/Josea4848/cronolata/releases/latest).

![Menu](imagens/menu.jpg)

| 1957 | 1977 |
|---|---|
| ![1957](imagens/1957.jpg) | ![1977](imagens/1977.jpg) |
| **2089** | **2240** |
| ![2089](imagens/2089.jpg) | ![2240](imagens/2240.jpg) |

The game opens with who made it, a warning about flashing lights and the advice to wear headphones, while it loads behind them. Any key goes
to the next card and Esc goes straight to the menu.

A new game starts with you driving up to the gate, in 2089. Esc skips it.

![Arrival](imagens/chegada.jpg)

The Station stands alone in a mountain valley. The garden is the same in all four eras: tended in
1957, neglected in 1977, dead in 2089 and swallowed by the forest in 2240.
The night of the accident, in 1977, is a thunderstorm: the rain wets the floor, the windows and the Tin, and sounds muffled indoors.

| Garden | Plaza |
|---|---|
| ![Garden](imagens/jardim.jpg) | ![Plaza](imagens/praca.jpg) |
| **Laboratory** | **Director's office** |
| ![Laboratory](imagens/laboratorio.jpg) | ![Director's office](imagens/diretoria.jpg) |

Outside there are an exposed-concrete gatehouse, for pedestrians only, a car on display in the plaza and, behind the
fence, the garage, which can be seen through the bars but not visited.

![Gatehouse](imagens/portaria.jpg)

The rooms belong to a power plant that is also a company: a reception with badges and a telephone switchboard, separated from the
laboratory and the director's office by a wood and glass partition, turnstiles and a monitoring booth before the Cronotron, a waiting area,
an exhibition, a laboratory, a workshop and a greenhouse. Almost everything can be
examined, and some things work: television, fan, centrifuge, Bunsen burner, emergency
shower, grinder, lathe, hoist, irrigation, pendulum and turnstiles. None of it is needed to finish the game.

| Lobby | Reception |
|---|---|
| ![Lobby](imagens/saguao.jpg) | ![Reception](imagens/recepcao.jpg) |
| **Exhibition** | **Workshop** |
| ![Exhibition](imagens/exposicao.jpg) | ![Workshop](imagens/oficina.jpg) |

The posters on the walls and the magazines of the waiting room are drawn by code as well, in the style of their time. The rack and the
table have one set of magazines in 1957 and another in 1977.

![Posters and magazines](imagens/cartazes.jpg)

The four plants on the greenhouse bench are the same in every era. The one you take in 1957 is missing from the others.

![The greenhouse bench in 1977](imagens/bancada.jpg)

The book on the bench, "Plants of the Mountains", has sixteen species in alphabetical order. The pages turn with the arrows, the wheel
or a click; on a controller, with LB and RB.

![Plant book](imagens/livro.jpg)

The green terminal look belongs only to the time machine. The rest of the Station is made of wood,
enamel and brass, in the style of the 1950s, and the menus follow the colors of the signs.

| Chrono-Tin | Power panel |
|---|---|
| ![Chrono-Tin](imagens/crono-lata.jpg) | ![Power panel](imagens/quadro.jpg) |
| **A cartridge going into the Tin** | **The player's body and shadow** |
| ![Cartridge](imagens/cartucho.jpg) | ![Shadow](imagens/sombra.jpg) |
| **Flashlight in the director's office** | **The alarm of 1977** |
| ![Flashlight](imagens/lanterna.jpg) | ![Siren](imagens/sirene.jpg) |

Jumping through time is like changing channels on an old TV: the picture loses sync, hisses, and the
other era rolls in, in black and white, until the color locks. It takes about a second.

![Jump](imagens/salto.jpg)

## The puzzles and the story

The game has no list of objectives and gives no hints. The only notice comes at the end, when a single conversation is left. On the night of 16 May 1977
many things failed at the same time, and it is up to you to find out what, why, and in which era it can be fixed. Most of it can be done in any order.

What is known about the accident is scattered over papers, posters, eight reel tapes and three films. Not everyone tells the same
version, and not every instrument tells the truth. Everything you read, hear or watch stays in the Tin's ARCHIVE for later,
sorted into manuals, papers, tapes and films. A tape played there goes along with you; a recorder stays where it is, and its
voice fades as you walk away.

| Newsreel of 1957 | The Tin's archive |
|---|---|
| ![Newsreel](imagens/cinejornal.jpg) | ![Archive](imagens/arquivo.jpg) |
| **Cronotron command desk** | **V.A.L.D.I.R.'s memory** |
| ![Command desk](imagens/console.jpg) | ![Memory](imagens/memoria.jpg) |

## Build and play

To play, just [download the game](#cronolata). To build it yourself, you need a C++20 compiler, CMake 3.20+, SDL 3.4+ and a graphics card with OpenGL 4.5.

```bash
cmake -S . -B build
```
```bash
cmake --build build -j
```
```bash
./cronolata
```

It opens in full screen. To open it in a window: `./cronolata --janela`. F11 switches between the window and the full mode in use.

On laptops with two graphics cards, the game asks for the dedicated one. The FPS counter, in the settings, also shows the name of the card in use. To leave the choice to the system: `./cronolata --placa-do-sistema`.

The game is available in Portuguese and English. The first time, it follows the system language; after that, change it in
Settings > Game > Language, even in the middle of a game. To open it directly in one of them: `./cronolata --idioma en` or `--idioma pt`.

The language applies to menus, hints and captions. The world always speaks English: the recorded voices, the big sign, signs, posters, papers, books, panels
and the Chrono-Tin's screen. To read any of them in your own language, in plain type, use **Read** (R, or LT on a controller). It opens a
black box on top of the object, and it also helps those who play in English and only want easier type.

![Read open over the plant book](imagens/ler.jpg)

## Controls

Keyboard, mouse or controller. The game notices which one you are using and changes the hints on screen.
With an Xbox controller, the hints show the drawn buttons.
Everything in the table can be changed in Settings > Controls, except selecting items and, on a controller, walking and looking.

| Action | Keyboard and mouse | Controller (Xbox names) |
|---|---|---|
| Walk | WASD | left stick |
| Look | mouse | right stick |
| Run | Shift | L3 (lasts until you release the stick) |
| Use, take, open | E | X |
| Read in your language, in plain type | R, or the Read button on screen | LT |
| Raise the Chrono-Tin | Tab | Y |
| Flashlight | F | R3 |
| Notepad (write and draw) | N | VIEW |
| Select an item | mouse wheel, or 1 to 9 | LB, RB |
| Drop the selected item | Q | B |
| Jump straight to 1957, 1977, 2089, 2240 | F1, F2, F3, F4 | D-pad ↑, →, ↓, ← |
| Pause | Esc | MENU |

| With the Tin raised | Keyboard and mouse | Controller |
|---|---|---|
| Choose the era | mouse wheel, or click on the year | D-pad ↑ ↓ |
| Jump | click on the picture, or again on the chosen year | A |
| Change page (jump, items, archive, map) | click on the tab, or right button | LB, RB |
| In the items: select one | wheel, arrows, numbers or click | D-pad ↑ ↓ |
| In the archive: choose, open | wheel or arrows, click or Enter | D-pad ↑ ↓, A |
| In the archive: change group | click on it, or keep going past the last one | D-pad ↑ ↓ |
| Lower it | Esc or Tab | B or Y |
| Calibrate: frequency and amplitude | drag the bars, or movement keys | left stick |
| Calibrate: phase, only for 2240 | drag the bar, or Space and Shift | LB, RB |
| Skip the cartridge animation | E, Tab, Esc or click | any button except the D-pad |

With Read open: wheel, arrows or stick scroll the text; ← and →, or LB and RB, turn the page of the book; R, E, Esc, a click or B close
only the box, and the object stays open.

Quitting the game and starting a new game over a saved one ask for confirmation in a box on screen. Cancel is already marked.

On panels and readers: arrows or mouse, Enter confirms, Esc leaves. On a controller: D-pad, A and B.
The punched card coming out can be skipped with E, Enter, Esc, a click, A or B. A film only closes with Esc, the right
mouse button, B or MENU. The same buttons skip the camera's way out and the credits at the end of the game.

What you carry appears in a bar at the bottom of the screen, with no need to raise the Tin. An item is only used, planted
or handed over while it is selected, with the gold frame. Choosing the same number again empties the hand, and
the wheel also goes through the empty hand. The bar also works on the terminals and on the requisition, which take an item.

The selected item can be dropped. It stays on the floor where it fell, in that era, until you pick it up again. With the cell on the
floor, the jump is free. Picking up an item when you already carry another of the same kind swaps the two.

![Item bar](imagens/itens.jpg)

The notepad has four sheets, saved automatically. It opens at any moment while you walk around the
Station, on pause or straight from an open note. Type to write and drag the mouse to
draw; the right button erases strokes. A controller can draw, but writing needs the keyboard.

Stuck? Read the Tin's ARCHIVE again: the answer is almost always in two different places, and sometimes they disagree.
The step by step is in [SOLUTION.md](SOLUTION.md) (it gives everything away).

## Settings

They are in the main menu and on pause (Esc during play). Every change applies at once; on leaving the screen, the game asks whether to save
or discard, and discarding brings back what was there before. Q and E, or LB and RB, change tabs.

| Tab | Options |
|---|---|
| Screen | display mode (window, borderless or full screen); resolution (in full screen, the ones your monitor offers; in the other two, it is the size of the window); resolution scale, with the size the 3D is really drawn at beside it; brightness, on a bar you can drag, with the scene showing behind while you adjust it; VSync, maximum FPS, show FPS |
| Graphics | performance mode; shadows, reflections, ambient occlusion (on or off), fog, anti-aliasing (off, FXAA or TAA), detail distance, distant textures, glow of the lights, image filter, field of view |
| Game | language; mouse and controller sensitivity, on bars you can drag; invert vertical axis, walking sway, screen shake, vibration, show on Discord |
| Sound | master, music and effects volume, on bars you can drag with the mouse; the arrows move them one by one, and holding keeps going |
| Controls | keys and buttons |

**Performance mode** is one option for slower computers, such as laptops with only the graphics built into the processor, where the game starts
with it on. It rules the shadows, reflections, occlusion, fog, anti-aliasing, distances, glow and resolution scale: it draws the 3D with at most as many
pixels as 1280 x 720, and with fewer while the game does not reach 40 pictures per second. Texts and menus stay at full resolution. What
you had chosen in those options comes back when you turn it off.

The image filter puts a fine grain, monitor lines and a light dithering over the scene: Off, Light,
Medium (default) or Strong. It goes away when you raise the Tin or use a device, so it doesn't get in the way of reading.

With Discord open on the same computer, your profile shows the game, the year you are in and for how long you have been playing. To hide
it, turn off Settings > Game > Show on Discord.

![Controls](imagens/controles.jpg)

## Where the data is kept

Progress is saved automatically in `~/.local/share/cronolata/`: `save.txt`, `config.txt` and
`notas.txt` (the notepad).

## Code

The comments are in English. The text of the game is written in Portuguese in the code, and that text is also the key to its translation, in
`src/lang_en.cpp`. The commands of the automatic player, in `tests/`, are Portuguese words, explained in the code guide.

| File | What it does |
|---|---|
| `src/world.cpp` | builds the place in each era, from the state of the game |
| `src/story.hpp` | all the texts, papers and speech |
| `src/game.cpp` | rules, movement, jumps |
| `src/puzzle.cpp`, `src/panel.hpp` | devices and puzzles: drawer cabinet, terminals, fuse, vacuum, requisition, cards and clocks |
| `src/rings.cpp`, `src/brakes.cpp` | the Cronotron shutdown: rings, brake, stripe of paint, command desk, big board and red button; their models |
| `src/films.cpp` | audio tapes, film scripts and the Tin's archive |
| `src/archive.cpp`, `src/archive.hpp` | where papers, tapes and projectors are; their models |
| `src/ui.cpp` | the Tin's screen, the Station's panels, menus, notepad |
| `src/intro.cpp` | what comes before the menu: the maker's mark, the warning about flashing lights, the headphones; the loading screen |
| `src/read.cpp` | Read: finds the sign at the center of the screen, collects the text of the object and draws the box |
| `src/lang.cpp`, `src/lang_en.cpp` | languages: looking up a translation, and the English table |
| `src/drop.cpp` | dropping the selected item, which stays on the floor until it is picked up |
| `src/gamepad.cpp` | controller: buttons, sticks, vibration |
| `src/icons.cpp` | controller buttons drawn in the hints |
| `src/render.cpp`, `src/shaders.hpp`, `src/bake.cpp` | graphics |
| `src/gpu.cpp` | picks the dedicated card on Linux laptops with two of them |
| `src/textures.cpp`, `src/parts.cpp`, `src/props.cpp` | textures, parts and objects |
| `src/portraits.cpp` | the director's portrait and the photos on the wall: solid figures, lit and turned into a painting or a photograph |
| `src/prints.cpp`, `src/covers.cpp` | posters; magazine covers and the people drawn on them |
| `src/decor.cpp`, `src/garden.cpp` | furniture of the rooms; plants, trees and lamp posts |
| `src/interior.cpp`, `src/benches.cpp` | objects of the lobby and the Cronotron; of the laboratory, workshop, greenhouse and director's office |
| `src/aged.cpp` | the furniture as it is found in the ruins of 2089 and in the forest of 2240 |
| `src/rooms.cpp` | where each of those objects goes, in each era; reception partition and blinds |
| `src/gate.cpp` | gatehouse, garage and the car on display |
| `src/sidewalk.cpp` | the sidewalk between the fence and the road |
| `src/shed.cpp`, `src/suit.cpp`, `src/calendar.cpp` | workshop windows; jump suits; wall calendar and Dr. Fairfax's diploma |
| `src/arrival.cpp`, `src/junker.cpp` | the arrival that opens a new game; the scrap car |
| `src/toys.cpp`, `src/toys.hpp` | lines for examined objects, and machines that turn on |
| `src/body.cpp` | the player's body: clothes, arms, stride and the silhouette of the shadow |
| `src/hands.cpp`, `src/hold.cpp` | hands, with fingers that close around what they hold; the selected item in the right hand |
| `src/office.cpp` | the director's office: fireplace, chandelier, bust, globe, telescope, record player and so on |
| `src/aurora.cpp` | the Station's big sign, with a font of its own |
| `src/audio.cpp` | sounds and music, all synthesized |
| `tools/trailer/` | films, cuts and scores the trailer |
| `src/speech.cpp`, `src/voices.bin` | what the characters say, recorded by `tools/voices.py`; the scenes with people are in `tools/scenes.json` |
| `src/discord.cpp` | what your Discord profile shows |
| `src/bot.cpp`, `tests/` | automatic player and its scripts |

How it all fits together, and how to create puzzles and eras: [docs/CODE-GUIDE.md](docs/CODE-GUIDE.md).

Models, textures, sounds and music are generated by code.

**Built with Fish Audio:** the people's voices were recorded with [Drama 3](https://huggingface.co/fishaudio/drama-3), under the Fish Audio Community License. V.A.L.D.I.R., the loudspeaker and the
speaking clock were recorded with [Qwen3-TTS](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign) and [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M), both under the Apache 2.0 license. None of the models is in the game.

The only third-party fonts are JetBrains Mono, Noto Sans, Noto Serif and Noto Serif Display, embedded in `src/font_data.inc` and `src/font_print.inc`, under the
[SIL OFL 1.1](licencas/OFL-fontes.txt).

## Tests

None of them opens a window or plays sound.

```bash
mkdir -p saida && ./cronolata --tamanho 1280 720 --teste tests/partida.txt --saida saida
```
Plays from the start to the credits with real keys and collision, and saves one photo per stage.
With `--controle` at the end, it plays the same game with a virtual controller only.

```bash
./cronolata --teste tests/config.txt --saida saida
```
Opens the settings with Esc and checks options, key remapping and the question on leaving, with keyboard and mouse.

```bash
./cronolata --teste tests/controle.txt --saida saida --controle
```
Checks menus, button remapping, pause and screens with the controller.

These run the same way:

| Script | What it checks |
|---|---|
| `tests/menu.txt` | the questions for quitting and for a new game, with keyboard and mouse, and that canceling erases nothing |
| `tests/bloco.txt` | the notepad |
| `tests/lata.txt` | the mouse on the Tin's screen |
| `tests/itens.txt` | selecting items with the wheel, the numbers, the Tin and the controller; the robot and the garden bed with and without the right item selected; and old settings files |
| `tests/uso.txt` | every other place that takes an item: nothing happens until it is selected |
| `tests/largar.txt` | drops every item with the key, with the Tin raised and with the controller: the unique ones stay on the floor through jumps and saves and can be picked up; the others can be obtained again |
| `tests/chegada.txt` | the arrival by car: what each shot shows, that only Esc skips it, and where it leaves the player |
| `tests/fita.txt` | the cartridge going into the Tin |
| `tests/fitas.txt` | plays every tape to the end: each line has its recording |
| `tests/gravador.txt` | walks away from a recorder and back: strength, side and muffling of its voice, which a tape on the Tin does not have |
| `tests/muda.txt` | each seedling in each era of the garden bed, the pages of the plant book and old saves |
| `tests/salas.txt` | aims at and uses every object that can be examined or turned on, in the five versions of the place; that each one responds, and that the workshop pipe blocks the way |
| `tests/arquivo.txt` | opens papers, tapes and films from the Tin's archive, uses the newer panels with the mouse and loads an old save |
| `tests/ordem.txt` | plays in another order (2240 before 1977, with both cartridges at once) and makes mistakes on purpose |
| `tests/parada.txt` | goes through the command desk with the arrows, checking that no value changes without ENTER, and causes every mistake of the shutdown |
| `tests/guiche.txt` | makes every possible request at the reception counter, tries the wrong gaskets and uses both panels with the mouse |
| `tests/final.txt` | plays only the ending, with and without `--controle`: objective, conversation, camera leaving the plant, credits and back to the menu |
| `tests/idioma.txt` | changes the language in the middle of a game, and checks that the notepad is not translated |
| `tests/ler.txt` | opens Read on a book, manual, sign, panel, drawer cabinet, requisition and the Tin, in both languages, with keys and with the button on screen |
| `tests/piso.txt` | the footstep sound of each floor |
| `tests/chuva.txt` | the rain of 1977 falls only where there is no roof; the Tin gets wet outside, dries inside and arrives wet in another year |
| `tests/colisao.txt` | walks into the reactor, the laboratory tank and the rocket statue from 32 sides and in every era: no invisible barrier around them |
| `tests/abertura.txt` | the opening: order and time of the three cards, what skips one and what skips them all |
| `tests/carga.txt` | the menu opens with one era lit, and playing waits for the others (needs `--rapido`) |
| `tests/atravessar.txt` | sweeps the building in every era: nothing that stands on the floor can be walked through |
| `tests/cruzar.txt` | in the repaired 2089, no new object goes through another, the way of the train is clear and no turnstile is heard at the gate of light |
| `tests/passo.txt` (with `--controle`) | that the supporting foot does not slip and that the leg always reaches the ground |
| `tests/carro.txt` (with `--controle`) | runs into the car in the plaza from six sides and in every era: nobody gets inside it |

Any script runs in English with `--idioma en` at the end. It fails if any text appears without a translation.

```bash
python3 tests/textos.py
python3 tests/vozes.py
```
Check, without opening the game, that every text in the code has a translation, that every spoken line has a recording and that none is left over.

```bash
python3 tests/discord.py
```
Plays with a pretend Discord and checks what reaches the profile. It does not touch the real one. Linux only.

```bash
./cronolata --som som.wav
```
Measures all the effects, ambiences and music, and writes a demo.

```bash
./cronolata --passos saida
```
Writes the four options for the footstep on tile, one per file, to compare by ear.

## License

The code is under the [MIT license](LICENSE): anyone may use, change and share it, also in paid work, as long as the copyright notice goes
along. The models, textures, sounds and music come out of that code and follow the same license.

These parts have terms of their own:

- **Recorded voices** (`src/voices.bin`): not under the MIT license. They may be shared with the game and with versions made from it, but the
  [Fish Audio Community License](https://github.com/fishaudio/fish-speech/blob/main/LICENSE) forbids, among other things, using the recordings
  made with Drama 3 to train voice models.
- **Fonts** (`src/font_data.inc`, `src/font_print.inc`): [SIL OFL 1.1](licencas/OFL-fontes.txt).
- **SDL 3**, which goes inside the downloads: [zlib license](licencas/SDL3.txt).
