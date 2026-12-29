# Code guide

To play, see the [README](../README.md). This guide is for anyone who is going to work on the game.

Comments and documents are in English. Three things are still in Portuguese, because the program depends on them: the text of the game inside the code
(it is the key to the translation, see [Languages](#languages)), some names in the code and in the saved game, and the commands of the
[automatic player](#automatic-player).

## The central idea

The scenery of each era is computed from scratch from two things: the era and the `State`.

```
buildEra(era, State) -> mesh, collision, lights, interactions, screens, particles
```

The `State` (in `src/world.hpp`) is everything the player has already changed, and it is all that goes into the save.
That is why an action in 1957 shows up in 2240 with no special code: the builder of 2240 looks at
`s.bed` and `s.bedEra` (which seedling is in the garden bed, and since when) and decides whether there is an ipê.

The path of an action:

1. `Game::findTarget` finds the interaction under the aim.
2. `Game::use` changes the `State` and calls `changed()`.
3. `changed()` compares the `signature()` of each era, rebuilds only the ones that changed, and saves.
4. The indirect light of the rebuilt era is recomputed in the background.

What moves (doors, rings, robot, the Tin) does not go into the era's mesh. Those are parts from
`src/parts.cpp`, placed every frame in `Game::dynList`.

## Where to change things

| I want to change | Place |
|---|---|
| Texts, notes, speech | `src/story.hpp` |
| Plant book | text in `N_LIVRO` (`src/story.hpp`), one line per species: `name\|text\|handwritten note`. Page in `Game::drawBook` and turning in `Game::turnPage` (`src/ui.cpp`). Drawings in `herb` (`src/textures.cpp`), in the same order, four per texture (`T_HERBAL`, `T_HERB2` to `T_HERB4`). If you add a double page, change `BOOK_PAGES` |
| Texts of the panels and readers | `src/ui.cpp` |
| Translations | `src/lang_en.cpp`; see [Languages](#languages) |
| Walls, doors and puzzle pieces | the function of each room, in `src/world.cpp` |
| Furniture and clutter of the rooms | `Build::furnish`, in `src/world.cpp`; the models are in `src/props.cpp` and `src/decor.cpp` |
| Objects of each room | `Build::dress`, in `src/rooms.cpp` (place and era); the models are in `src/interior.cpp` and `src/benches.cpp`, and the worn-out ones of the ruins in `src/aged.cpp` |
| Gatehouse, garage and the car in the plaza | `Build::gatehouse`, `Build::garage` and `Build::carShow`, in `src/gate.cpp`; texts `K_GUARITA`, `K_GARAGEM*` and `K_CARRO*`, in `src/story.hpp` |
| Partition between the reception and the plant's areas | `Build::controlled`, with `screenWall` (a stretch) and `screenGate` (an opening), in `src/rooms.cpp`. Two stretches go up to the wall and enclose the entrance to the Cronotron: without them, it can be reached without passing the turnstile. In the repaired 2089 both have a white version, with the same collision |
| Lobby blinds | `Build::blinds`, in `src/rooms.cpp` |
| Cronotron turnstiles | position in `TRI_X` and `TRI_Z` (`src/toys.hpp`), used by the model, the collision and the spin. In the repaired 2089 a gate of light (`Props::speedGate`) takes their place |
| Wood | `M_WOOD` on furniture: only the grain, which follows the rotation of the piece (the angle goes in `Vtx::uv`). `M_PLANK` on the floor: boards with gaps, by position in the world. Drawn in `src/shaders.hpp` |
| Cronotron rings | `Props::ringBody` (`src/parts.cpp`) makes the body of each ring, with twelve identical cuffs. Nothing on the ring tells which position is right: the stripe of paint does (`P_RISCO`, and `P_RISCOB` on the base) |
| Exposed concrete | material `M_BOARD` (`src/mesh.hpp`), drawn in `src/shaders.hpp`: formwork boards, stains and, in the ruins, exposed rebar |
| What is read when examining an object | table `GAGS`, in `src/toys.cpp` |
| Machines that turn on | `TOYS`, in `src/toys.hpp`, and `Game::useToy`, `toyStep`, `toyItems`, `toyLights` and `toyParticles`, in `src/toys.cpp` |
| Terrain, road and forest | `landY`, `roadZ` and `Build::ground`, in `src/world.cpp` |
| Woods around the station | the three belts at the end of `Build::ground`: whole trees with roots and branches up to 46 m, simpler ones up to 112 m and five-leaf ones on the hills, with the undergrowth planted last, between them. Nobody gets past the fence, so the detail of each tree is chosen when it is planted and never changes in the game. `belt` spreads them over a loose grid, `room` lowers a tree until it is clear of the road, the wires, the poles, the view of the train and the garden's sun, and `wired` drops any with a branch on the power lines. They have their own dice, so changing them moves nothing else. In 2089 they are dead trunks. Cost: about 0.2 ms of a 3.5 ms frame outdoors at 1920 × 1080 (RX 6650 XT) |
| Garden | `BEDS` (garden beds) and `Build::garden`, in `src/world.cpp`; the plants are in `src/garden.cpp` |
| Director's office | `Build::diretoria` (walls, ceiling, wallpaper) and `Build::furnish` (furniture), in `src/world.cpp`; the models are in `src/office.cpp` |
| The Station's big sign and font | `src/aurora.cpp` |
| Room signs | `Build::signAt`, in `src/world.cpp` |
| Image filter | table `LV` in `Renderer::finish` (`src/render.cpp`) and `uFilt` in `FS_FINAL` (`src/shaders.hpp`) |
| Sky, sun, fog and color of an era | `eraLook`, in `src/world.cpp` |
| Signs and papers | `src/textures.cpp` |
| Posters | `src/prints.cpp`, one function per poster; `Build::poster` hangs them. See [Posters and magazines](#posters-and-magazines) |
| Magazine covers | `src/covers.cpp`, twelve covers in three textures. `Props::cover` finds one; `Props::magRack` and `Props::loungeTable` choose which appear in 1957 and which after it |
| People on the covers | `face`, `eye` and `neck`, in `src/covers.cpp`: flat drawings on a `Grid` measured by the eyes. `Look` has the colors, the eyes, the smile and the brows; hair and clothes are drawn cover by cover |
| Pictures with people | `paintPortrait` (Dr. Fairfax's portrait) and `paintPhoto` (the four photos), in `src/portraits.cpp`. A person is a `Man`: place, where the body and the head turn, where each wrist is, and the smile. `man`, `valdir` and `rocket` are the models; `shoot` lights the scene; it then becomes brush strokes or sepia paper. The portrait's frame is `Props::giltFrame` |
| Door of the director's office | axis, height and color of the hinges in `HINGE*` (`src/world.hpp`); the fixed half is in `src/world.cpp` and the turning one is the part `P_HINGE` |
| Safe | the dials are in `State::disco` and are saved on leaving. Whoever turns the third one sees a rust stain, left by the pointer, on the right number (`ST_SAFE`, in `Game::drawStation`): without it, the clue would be lost |
| Puzzle rules | `Game::use`, in `src/game.cpp`, and `stationKey`, in `src/ui.cpp`; the Cronotron ones in `src/puzzle.cpp` |
| The final shutdown | `src/rings.cpp`: `pullLever` (brake), `turnRing` (position), `stepRings` (movement and verdict) and `pressButton`. The right position is `RING_SOL`, in `src/textures.hpp`. `State::stops` counts the stopped rings, from the outside in |
| Command desk | `ctl` (place of each control), `consoleKey`, `consoleHover` and `consoleBoard`, in `src/rings.cpp`. An arrow only changes `cursor`; a value only changes in `ok` |
| Brake, paint and wiring | models in `src/brakes.cpp`: shoes, rods, stripe, cans, big board, button conduit and green cable |
| Shutdown circuit board | `Game::circuit` (what lights up), in `src/rings.cpp`; drawing in `Props::stopBoard` and `boardPiece` (`src/brakes.cpp`); plates in `T_ANNUN` |
| Drawer cabinet, terminals and fuses | `DRAWERS`, `BORNE`, `SCRAM` and `FUSE_A`, in `src/story.hpp`; screens in `Game::drawNewStation` |
| Audio tapes | speech in `TAPES` (`src/story.hpp`), place in `TAPE_AT` (`src/archive.hpp`), voices and sound of the scene in `tools/scenes.json`; see [Voices](#voices) |
| Films | shots in `FILMS` (`src/films.cpp`), place in `FILM_AT` (`src/archive.hpp`), film look in `uFilm` (`src/shaders.hpp`) |
| The Tin's archive | `Game::archive`, `Game::shelf` (the group on screen) and `Game::openEntry`, in `src/films.cpp`; which papers are manuals in `isManual` (`src/story.hpp`); drawing in `Game::drawLata` |
| V.A.L.D.I.R.'s conversation | `VALDIR_SAY`, in `src/story.hpp`. These are stories, never advice |
| Sounds, ambiences and music | `src/audio.cpp` |
| What Discord shows | text in `Game::presence` (`src/ui.cpp`); see [Discord](#discord) |
| Keys, buttons and default values | `Config`, in `src/game.hpp`, and `Config::defaults`, in `src/game.cpp` |
| Controller | `src/gamepad.cpp` |
| The player's body, stride and shadow | `src/body.cpp` |
| Hands and the way of holding each object | `src/hands.cpp` |
| Item shown in the right hand | `src/hold.cpp`: which part, place and grip for each `Item`. An item in the hand keeps the flashlight in the pocket |
| Jump suits in the lockers | `src/suit.cpp` |
| Windows of the workshop | `Build::shedWindow`, in `src/shed.cpp` |
| Wall calendar of the director | `src/calendar.cpp`: page, picture and the mark on the 17th |
| Dr. Fairfax's diploma | `src/calendar.cpp`: `diploma` draws the paper, `Props::framedDiploma` models the frame, the seal and the lamp |
| Blast door lever | box in `Props::doorLever`, arm in `P_LEVER`; `Game::animate` lowers the arm (`AN_LEVER`) and only then releases the door (`AN_BLAST`) |
| Time capsule | body in `Build::hall` (`src/world.cpp`), lid in `P_CAPLID` and the bar that holds it in `P_CAPARM`, both placed in `Game::dynList` from one angle (`AN_CAP57`, `AN_CAP77`). `State::lids` says in which eras it is open: storing the cell closes both, and in 1977 the first use opens the lid and the second takes the cell. The cell lights the inside while the lid is up (`Game::render`) |
| The 2089 without the accident | what is new there is in `src/future.cpp`: `Build::future` puts it in the world after everything else (`EraWorld::added` marks where it starts) and `Game::futureItems` moves the train (`railAt`, `railX`) and the flying watering cans (`wateringAt`). `cleared` keeps the trees away. After changing any of it, run `tests/cruzar.txt` |
| Sidewalk in front of the station | `Build::sidewalk`, in `src/sidewalk.cpp`: the same slabs in every era, with an age for each; `DIPS` says where it is lowered (gate and garage) and `paved` keeps the plants off it |
| Lobby of the repaired 2089 | `Build::lobby`, in `src/future.cpp`: gates, counter of days over the door, two screens (`T_TREM` and `T_HOJE`), globe (`POS_GLOBE`), lit beams and ring lamps. The conversation with V.A.L.D.I.R. ends the game, so what tells the years has to be in sight from the way out of the Cronotron or behind the robot. The old finishes change with `fim` in `src/rooms.cpp` and `src/world.cpp` |
| Surface made from a function | `Props::skin`, in `src/props.hpp`. The normals come from the slope of the function, so it cannot jump: a step (`v < .5f ? 0 : h`) leaves a wall with the normal of a floor, and the shadow breaks into dots on it. Use a rounded edge, as in the kerbs of the flower beds |
| Doors | position of each one in `Game::dynList` (`src/game.cpp`). None goes into the wall: the blast door and the sliding ones run in front of it (rails in `Build::core` and `Build::slideTrack`), the rolling ones disappear into their box (`Build::rollBox`, one slat per part, `P_SLAT`) and the director's one swings on the inner face. For a new leaf, add up half a wall (0.15 m), the jamb (0.035 m) and the handle before choosing the plane |
| Material requisition | list `MATERIAL` and the format of `State::pedido`, in `src/story.hpp`; screen in `Game::drawForm`, replies in `Game::reply`, gasket in `Game::usePump` (`src/puzzle.cpp`); counter in `Props::formDesk` (`src/archive.cpp`) |
| V.A.L.D.I.R.'s cards | tasks in `TASK`, rooms in `ROOMS` and rule in `cardOk`, all in `src/story.hpp`; screen in `Game::drawPunch`; the card coming out is `Game::punchStep` (timing and sounds) plus the part `P_CARD` in `Game::puzzleItems`; handing it over is in `Game::talkValdir`. The effect of each card is read from `State::prog` (tank: `State::wet`; car: `Build::carShow`) |
| V.A.L.D.I.R.'s manual | text in `MANUAL_ROBO` (`src/story.hpp`), one page per item, with the markup explained there. The task list comes from `TASK`. Screen in `Game::drawManual`; figures `T_ROBO_FIG` and `T_ROBO_CAPA`; the booklet on the floor is `Props::robotManual`. Every paper with pages goes into `Game::bookPages` |
| Arrival by car, when a new game starts | `src/arrival.cpp`: path of the car, camera of each shot, how the player gets out, dust and sounds. The body is only drawn from the cut to the boots on (`Game::bootsOut`), because until then it waits at the spot where the car will stop; length in `ARRIVE_END` (`src/story.hpp`). The car itself, which stays parked outside in 2089, is `src/junker.cpp` |
| End of the game | path of the camera in the table `SAIDA` (`src/films.cpp`): moment, position and where it looks. Objective on screen in `Game::goal`. Length of the credits in `CRED_T` (`src/game.hpp`) and text in `Game::drawCredits` |
| Running clocks and the radio of 1957 | `CLOCK_AT` in `src/archive.hpp`, `Game::clockMin` and `Game::turnDial` in `src/puzzle.cpp`. The five-minute delay applies everywhere: clocks, radio and film |
| Rest position of the rings | `RING_SOL`, in `src/textures.hpp`. The stripe painted in 1957 breaks and joins by itself from it. `pullLever` never lets a ring stop in the right position by luck |
| Items in the pockets | `Game::pockets` (`src/ui.cpp`) builds the list, for the Tin's ITEMS tab and for the bar at the bottom of the screen (`Game::itemBar`). The selected one is `State::hand`: 1 + `Item`, or 0 for the empty hand. A new item needs a name in `Item` (`src/game.hpp`), a drawing in `itemIcon`, and `holding(IT_...)` in the rule and in the label of every place that uses it |
| Dropping an item | `src/drop.cpp`. Whatever is dropped stays on the floor: `State::drop` keeps the era and the spot, in centimeters. The first four places (`Fallen`, in `src/world.hpp`) belong to the items in `ONE`, whose own state says they are on the floor; from `FL_LOOSE` on, a place takes any other item and also keeps which one it is and its value (`Game::carried` gives the matching pocket). A new item of this kind needs its model in `Game::dropItems`, its name in `Game::dropName` and, if it can be taken from only one place, a check with `State::lies` there. `Game::settleDrops` moves an item out of a spot that has been blocked since. `Game::dropAt` gives the height: the garden paving, the mats and the soil are above zero, so `EraWorld::survey` keeps the height of whatever covers the ground, taken from the mesh itself. In the garden of 2240 the item lies on the grass (`tallGrass`), and nothing stays among the plants of a flower bed (`thicket`): it falls beside it. On the floor, an item is aimed at as `target` -4 and below |
| Captions and voices | `Audio::speak` plays the recording and returns how long it lasts, `Game::startLine` keeps the caption on screen until the end of it, and `captionLines` (`src/panel.hpp`) releases the letters over that time. Lines of a recorded scene (`speech::talk` above 0) follow one another with the silences of the recording; any other line leaves 0.8 s before the next. To silence someone, use `Game::quiet`, which cuts the caption and the voice together. Clearing only `lines` leaves the voice alone |
| Cartridge animation | times `CART_*` in `src/game.hpp`, `Game::insertCart` and `Game::viewModel` in `src/game.cpp`, screen in `Game::drawLata` |
| Lightning of 1977 | `Game::storm`, in `src/game.cpp` (when and where), and `bolt`, in `src/shaders.hpp` (the drawing) |
| Rain of 1977 | `Look::rain` and `Look::rainDir`, in `eraLook` (how much and which way), and `src/rain.cpp`: `Renderer::rainMap` looks at the world from where the drops come and keeps the first thing each one hits, so it never rains under a roof; `Renderer::drawRain` draws the drops, the rings, the splashes and the eaves (`EAVES`) after the anti-aliasing, which would erase them. `GLSL_RAIN`, in `src/shaders.hpp`, wets floor, plants, metal and glass. V.A.L.D.I.R.'s film is dry on purpose: it was recorded before the storm |
| Drops on the Tin and on what is in the hand | `Game::rainStep`, in `src/rain.cpp`, fills `wetA` in the rain and dries it under a roof; `beads`, in `src/shaders.hpp`, draws them |
| Sound of the rain | `Audio::rain`, in `src/audio.cpp`, mixes three loops (open rain, roof heard from below, glass) and muffles them; `Game::rainStep` gives the mix of each room and `Game::sheltered` says where there is a roof |
| The ipê's hole in 2240 | `Build::breach`, in `src/world.cpp` |
| Garden bed and seedlings | `State::plant` in `src/world.hpp` (what each seedling becomes in each era), `Game::useBed` in `src/game.cpp` (planting, swapping, pulling out), `Build::bedPlant` in `src/world.cpp` (the grown plants) and texts `BED_*` in `src/story.hpp` |
| Greenhouse bench | the seedlings of 1957 are `Props::seedling`, those of the other eras are `Props::potted`, in `src/garden.cpp`; `Game::dynList` places the pots and removes the plant that was taken |
| Handwritten scribbles on the walls | `hand`, in `src/textures.cpp` |

## Adding a puzzle

1. Create the field in `State`, with a comment saying what each value means.
2. Include the field in the list `ST_I` (integers) or `ST_F` (decimals), in `src/game.cpp`. That is the list
   the save writes and reads.
3. In `Game::signature`, include the field in the eras whose scenery depends on it. If it is missing
   here, the scenery is not rebuilt and the change does not appear.
4. In `src/world.cpp`, draw the result and register the interaction with `act(...)`.
   If it is a new action, add it to the enum `Act`.
5. Handle the action in `Game::use`.
6. Spread the clues: at least two, in different eras and forms (paper, tape, film, object). None of them says what to do.
7. If the shutdown comes to depend on the new puzzle, put a part on the big board (`BoardPiece`, in `src/world.hpp`) and light it in `Game::circuit`.
8. Add the steps to `tests/partida.txt`, including the wrong attempt, and run the test.
9. Add the new texts to `src/lang_en.cpp` and run `python3 tests/textos.py`.
10. Update `SOLUTION.md`.

The puzzles follow four rules, taken from similar games:

- **The game does not tell.** There is no list of objectives (the only exception is the final conversation, after the victory), and no device says that something is missing. The player sees the symptom and works out the cause.
- **Mistakes are cheap.** A blown fuse can be replaced, a wire can change terminals, an arm that takes a blow goes back by itself. Nothing locks the game.
- **The answer is judged as a whole.** The final shutdown is only judged when the button is pressed, and each mistake fails in its own way (limp arm, blow, refusal or click).
  That tells what kind of mistake it was, not the right value, so trying one control at a time does not work.
- **A clue has a reason to exist.** It is there because someone worked in that place, not to help the player. Nobody writes the answer on the wall.
  The position of the rings only appears when the player marks it, in 1957; the order of the levers is seen in the arm that takes the blow. Before placing a clue, ask why that person would leave it there.

Prefer puzzles in which the player **changes the past and sees the result**, like the requisition and V.A.L.D.I.R.'s card. The wrong answer also changes the world, and the world
tells what went wrong. And keep at least two paths open at the same time: the map of what depends on what is in `SOLUTION.md`.

## Adding a paper to read

1. Put the name in `Note_` and the text in `NOTES`, in `src/story.hpp`, always at the end: the save stores the
   position. `s.notes` holds up to 31 papers.
2. Place it in the room with `note(...)` or, if it has a model of its own, with `act(A_NOTE, id, ...)`. The ones from the story are all
   in `Build::archive` (`src/archive.cpp`).
3. A paper tells what someone saw or thought. It does not give the player instructions.

## Adding a tape or a film

- **Tape:** name in `Tape_` and speech in `TAPES` (`src/story.hpp`, up to eight lines per tape), place in `TAPE_AT` (`src/archive.hpp`). The recorder,
  the reels and the entry in the Tin's archive come by themselves. What people say in it is a scene in `tools/scenes.json`.
- **Film:** name in `Film_` and a list of shots in `FILMS` (`src/films.cpp`). Each shot says where the camera starts, where it ends, where
  it looks, how long it lasts and its caption. A shot with a longer speech waits for it (`Game::shotDur`). Only Esc, B or the right button close the film. The shots are filmed in the era's own scenery, in whatever state the game is in. To
  choose the framing, use `filme`, `plano` and `foto` in the automatic player.
- **Both:** record the new lines; see [Voices](#voices).

## Adding an object to a room

1. Write the model as a method of `Props`: origin on the floor, front facing +z.
2. Place it in the function of the room, in `src/rooms.cpp`. `keep(id)` decides whether it still exists in the ruins and `tilt(id)` makes
   pictures crooked; the same `id` gives the same result in 2089 and 2240.
3. Register the collision. `Build` has its own version of the common floor objects (`stool`, `chair`, `trashCan`, `suitcase`, `boxes`,
   `plantPot` and others, in `src/build.hpp`), which measures the model and creates the collision with it. For anything else, draw it inside
   `placed([&] { ... })`, or use `solid(...)`. Then run `tests/atravessar.txt`, which fails if something can be walked through, and
   `tests/partida.txt`, to check that the way is clear. The player
   climbs steps of up to 46 cm without doing anything, and does not jump. The shape of the object decides what to use:
   - Collision boxes are always axis-aligned, so a single box around a large diagonal object would leave an invisible barrier around it. Use `solidRing(...)`, which follows the outline with small boxes and fills the core.
   - A curved shape needs narrow strips, like those of the reception counter, in `src/world.cpp`.
   - A round object uses `colR(base, radius, height)`, like the reactor: the player touches the disc and slides along the curve. Check it with `rodear`, in `tests/colisao.txt`.
4. Do not put new lights inside the building: the limit is 24 per era and 1977 already uses 21. Use the object's own
   glow (`emis`), which goes into the indirect light.

In the ruins, `stands()` tells whether the wall still exists at that point, and `roofed()`, whether there is still a ceiling. Ask both
before hanging anything, or the object will float in 2089 and 2240.

Nothing repairs itself between 2089 and 2240. Whatever fell in 2089 is still on the ground in 2240, in more pieces, sunk and overgrown.
The canopy over the entrance is the largest case: `Build::canopyRuin`, in `src/world.cpp`. V.A.L.D.I.R. cleared a passage there; keep it
free between x = -1.3 and 1.3, because it is the only way into the building in that era.

So avoid `if (!n89)` for something that broke: it makes the object come back whole in 2240. Use `ruin`, which covers the two eras.

Furniture ages in shape too, not only in color. There are two ways, both already behind the `Build` version of each model:

- **A model of its own for the ruins**, in `src/aged.cpp`: `sofaRuin`, `benchRuin`, `stoolRuin`, `sideboardRuin`, `potStackRuin`, `sacksRuin` and the
  furniture of the greenhouse. `wear` is 2 in 2089 and 3 in 2240, and what is broken at 2 is still broken, or gone, at 3.
- **`Build::slump(p, yaw, w, lean, draw)`**, for the rest: draws the model as always, but leaning over a broken foot and faded (`Props::fade`). Use a
  small `lean` when something stands on top of it, and call `act`, `look` and `solid` outside of `draw`, because they do not follow the slope.

These models draw random numbers of their own and give `g` back as it was, so changing one does not move the other objects in the room.

### Making the object respond

- **Examine only:** create a `G_` in `src/toys.hpp`, a row in `GAGS` with the lines for each era, and call `gag(...)`
  where the object is placed. The lines take turns with each use. Do not put puzzle answers in them.
- **Turning on and off:** create a `TOY_`, call `toy(...)` and handle on and off in `Game::useToy`. The part that spins or
  comes down is a `P_` part from `src/parts.cpp`, placed in `Game::toyItems`.

The state of the machines does not go into the save. Under the aim, they lose to the puzzle interactions.
Then run `tests/salas.txt`: it fails if any object cannot be aimed at or has no line.

## Adding an option

1. Create the field in `Config` (`src/game.hpp`) and include it in the list `CFG`, in `src/game.cpp`.
2. In `src/ui.cpp`, add the option to `SetId`, `FIELD` and `SET_NAME`, in the same position, and
   put it on a tab of `SET_TAB`.
3. Handle the change in `Game::adjust` and, if the value is not On/Off, in `Game::setValue`.

Volumes, sensitivities and brightness are bars that can be dragged: `isBar` says which options use the bar, and `Game::dragBar`
changes the value during the drag. With the arrows, the volume moves one by one; with the D-pad
held on a bar (`Game::onBar`), it repeats faster. "Back" is not part of the tab's list:
`Game::drawBack` draws it in the same place on all four.

The resolution is the only option that depends on the machine. `readSizes`, in `src/main.cpp`, asks SDL for the sizes of the monitor under the
window and hands them to `Game::setSizes`; `applyVideo` applies the choice. `resW` and `resH` at 0 mean the monitor's own size, so the setting
follows a change of monitor. While the arrows are being pressed, `resWait` holds the change, so the screen switches only once. It only matters in full screen (`full` at 1): borderless (2) covers the desktop as it is, and a window (0) has its own size.

The change applies at once, but what saves it is the answer to the question on leaving. When the screen opens, `cfg0` keeps a copy; `leaveCfg` compares the two
and, if they differ, asks; `revertCfg` undoes. An option that needs more than `applyGfx` and `applySound` to take effect must also be handled
in `revertCfg`. Use `storeCfg` instead of `cfg.save`: inside the screen it writes nothing. Closing the window without answering keeps what was saved.

## Asking before doing

`askOpen(ASK_...)` opens a box on top of the menu; `askText` gives the title, the notice and the two buttons, and `askPick` does what was chosen, in
`src/ui.cpp`. A new question needs a value in the enum in `src/game.hpp` and a case in each of the two. The answer marked at first is always the one that
loses nothing. ESC closes the question without answering (`askPick(-1)`), and `setMode` closes it too. In the scripts, use `conferir pergunta` and `conferir resposta` (0 yes, 1 no). `conferir salvo_sombra 2` reads the
value that is in the settings file; the name after `salvo_` is the same as in the other uses of `conferir`.

## Languages

The Portuguese text, written where it is used, is also the key to the translation. `src/lang_en.cpp` is a list of pairs:
the text in the code and the English one. Whatever draws or measures letters (`Canvas::text`, `Draw2D::text`, `textWidth`, `wrapText` and the big sign)
already translates by itself.

**New or changed text:** write it in Portuguese in the code, put the pair in `src/lang_en.cpp` and run `python3 tests/textos.py`. It
reports text without a pair, unused pairs, repeated pairs, and a different number of `{}`, of `|` or of lines.

- A sentence with parts that vary uses `trf("Plantar muda de {}", {name})`. The parts are translated too. If the order changes in the other
  language, the translation uses `{1}`, `{2}`. Do not join pieces of a sentence with `+`: word order changes from one language to another.
- The labels of the interactions stay in Portuguese inside. `usar` and `rotulo` look for them that way, in any language.
- What the player wrote goes inside a `KeepText`, which turns translation off.
- On posters and signs, a longer translation is squeezed until it fits the width of the original. That applies to title letters
  (`fontDisp`). For small ones, prefer a shorter translation.
- Passwords, numbers and symbols are the same in both languages, so that a puzzle does not change its answer. The words of the Vaughn Panel are
  always the English ones, with seven letters.
- Proper names stay: Aurora, Vaughn, Ted, V.A.L.D.I.R.

**The world speaks English.** What is written on an object uses `WORLD_LANG`, whatever the language of the menus. Whatever draws an object opens a
scope: `InTongue` for textures and meshes (`makeTextures`, `buildEra`, `buildPart`), `WorldText` for papers, panels, the Tin's screen and the title cards
of the films. Key hints and notices, even when drawn on top of a panel, are the game speaking: they go inside an `InTongue mine(lang)`. That is why
changing the language (`Game::setLang`) rebuilds no texture and no era.

**Read** (`src/read.cpp`). `Game::readable` says what there is to read: paper, panel, the Tin's screen or sign. The text is not written twice:
`readFill` draws the same object again in the game's language, with a `TextLog` open, which records each text and where it ended up. `rowsOf` joins whatever
is at the same height into one line. Papers and books use the text of the note directly.

- A new sign or poster already works if it is a `decal` with `M_DECAL`: `MeshB::decal` stores its place in `EraWorld::signs`, and only those
  with words stay. A lone number does not count, so that Read does not give away a password scratched on the wall.
- For a set of plates that is read all at once, add a `Sign` the size of the set, as in `Props::stopBoard`.
- On a new device, draw hints and notices only when `logging()` is false, or they will show up in the box.

**New language:** add it to `Lang` and `LANG_NAME` (`src/lang.hpp`), create the table next to `src/lang_en.cpp` and choose it in
`find` (`src/lang.cpp`). The embedded fonts only have the letters of Portuguese and English: other accents and the Russian alphabet need another
run of `tools/bake_font.cpp`.

## Input

Keyboard and mouse arrive through `Game::key` and `Game::mouseButton`; the controller, through `Game::joyEvent`.
An action with a key of its own is a `Bind`: it has a key in `Config::bind` and a button in `Config::joy`.

- In menus and devices the controller becomes keys: the D-pad is the arrows, A is Enter, B is Esc.
  So a new screen that works with arrows, Enter and Esc already works with the controller.
- `joyOn` tells which one was used last. Hints on screen use `keyName(B_...)` for actions and
  `hintText("[SETAS] ... [ENTER] ...")` for screens, and both change the text by themselves.
- The buttons follow the brand of the controller, in `joyLabel`: drawings for Xbox and unknown brands, names for
  PlayStation and Switch. D-pad and sticks are drawn for all of them.
- The numbers 1 to 9 and 0, the wheel, LB and RB select an item (`pick`, `stepHand`). They are not a `Bind`; if the player gives a
  number to an action, the action wins. `barOn` tells when the bar is in use: in play, and on the panels that take an item.
- `config.txt` starts with `keys 2`. Without that line, the file is from when the numbers were the quick jumps, and `Config::load` moves
  them to F1 to F4.
- A drawn button is one more letter in the text: `icon(IC_A) + " saltar"`. The drawing is in `Draw2D::button`
  (`src/icons.cpp`). On the Tin's screen it takes the color of the text. `keyTag` adds brackets only when it is a name.

## Adding an era

The game has four eras to visit and a fifth one, `EFIM`, which is the repaired future.
The right shutdown leads to `EFIM`. There the game follows a single order: objective on screen, conversation with V.A.L.D.I.R., the film `FM_SAIDA`, credits over the last view, and menu. After that, "Continue" returns to the lobby of `EFIM`, before the conversation.

1. `src/world.hpp`: enum `Era` and the table `ERA_YEAR`.
2. `src/world.cpp`: a case in `eraLook` and the differences in scenery in `buildEra`.
3. `src/ui.cpp`: `ERA_SUB`, the order in `ORD`, the texts of `RECEP` and the loops that today count
   up to 4 on the Tin's screen, which has room for four years.
4. `src/game.hpp` and `src/game.cpp`: the quick jump key (`B_E1` to `B_E4`), when the era
   becomes available and, if it needs a cartridge, the calibration in `waveGoal`.
5. `src/audio.hpp` and `src/audio.cpp`: a track in the enum `Track` and an ambience. The arrays
   `amb` and `la` have five fixed positions.

On loading, `Game::load` checks whether the player was left inside an object that has moved since the save and, if so, uses the nearest free spot in the same room.

The save stores the era as a number. Putting the new one in the middle of the enum changes the meaning of old saves.

## Graphics

| Stage | What it does |
|---|---|
| Indirect light (`src/bake.cpp`) | traces rays on the CPU and stores the light in a grid of probes |
| Geometry and shadows | sun with a map of up to 4096, lamps with cube shadows |
| Ambient occlusion | how much each point is closed in by its surroundings, at half resolution, from the depth of the picture (`FS_AO`) |
| Lighting | materials, screen-space reflections, volumetric fog |
| Finishing | average with the previous frames, anti-aliasing, bloom, automatic exposure, color of the era |
| Jump | analog TV channel change, with VHS tape glitches |

The jump is the function `channel`, in `src/game.cpp`. It takes the time since the start and returns four
strengths: `stat` (static), `sync` (tilted, torn picture), `roll` (rolling frame) and `tape` (late
color, ghost and VHS bands). The drawing is in `FS_FINAL`. The era changes at `TV_CUT`, hidden
by the static, so the static must be at its maximum at that moment. The sound is `S_CHANNEL`.

The options for shadows, reflections, ambient occlusion, fog and anti-aliasing come in through `Renderer::setQuality`.

The average with the previous frames (`FS_TAA`) runs in every anti-aliasing mode, because shadows, reflections, fog and occlusion use few samples per frame and rely on it to look clean. With the TAA, the camera also shifts by a fraction of a pixel per frame, and the average smooths the edges. With the FXAA it does not shift, and `FS_FXAA` smooths the edges afterwards, which keeps textures sharper.

Detail distance, distant textures and glow come in through `Renderer::setDetail`. `MeshData::split` separates the triangles under 3 cm of each block of scenery, and only those disappear from afar, so no wall or hill is ever missing. Measured on an RX 6650 XT at 1920 × 1080, the three together save 0.1 to 0.2 ms of 5.7: the cost of the frame is in its pixels. What helps a weak computer, on the same card:

| Settings | Time of the frame |
|---|---|
| default | 5.7 ms |
| no ambient occlusion | 5.1 ms |
| low fog | 5.0 ms |
| every graphics option at its minimum | 3.8 ms |
| resolution scale at 70% | 3.7 ms |
| resolution scale at 50% | 2.8 ms |
| every option at its minimum and scale at 50% | 2.3 ms |

The occlusion takes all of the ambient light it finds and also part of the direct light (`touch`, in `FS_LIGHT`): the shadow maps are too coarse for the line where a small object meets the table.
With the option off, the pass is skipped, its texture is cleared to white and the player's body stops darkening the floor around the feet (`bodyAO`). It costs about 0.9 ms at 1920×1080 on a Radeon RX 6650 XT.

### Shadow burned onto the wall

The shadow of 2089, in the Cronotron room, is not a decal: a decal has a hard edge and sits behind or in front of the paint.
`Look::burn` stores its center and the layer `T_BURN`, and the geometry shader (`FS_GEO`) darkens the wall itself, stripe,
plaster and all. In `burnFigure`, in `src/textures.cpp`, alpha is how much it darkens, penumbra included, and red
is the faded glow around it. Only the wall whose `x` matches the center, within 3 cm, receives the shadow.

### Device panels

Dials, lights, switches and reels are parts, not drawings. In `src/decor.cpp`: `gauge` makes a dial, `pilot` a
pilot light, `dialPanel` the panel with six dials and `brainPanel` the front of the Brain 57 computer. Only the scale and the name come from
a texture (`T_DIALS`, with nine scales, and `T_COMPUTER`). A glow `em` of 0 turns the lights off, and `old` removes dials,
glass and reels in the ruins.

### The player's body

It is in `src/body.cpp` and has two parts:

- `Game::stepBody` takes care of the stride. The supporting foot stays fixed to the ground of the world (`Foot`) and the other one goes to the next
  foothold. `stride` gives the length of the step for each speed. Whatever moves the character all at once must set
  `bodyOk = false`, so the feet go along.
- `Game::poseBody` dresses the body. The boots are ready-made parts (`buildBoot`): the leather is one distance field from toe to ankle (`leather`), turned into a mesh by the same `skinField` as the hands, and the seams, the welt and the sole follow its surface. A stitch that would miss the leather is left out. The shaft is a surface that bends with the leg: at the bottom it takes its width from the foot itself (`collarR`), so there is no step, and its box in `skinField` must stay wider than the leather or the mesh gets a hole. Jacket, trousers and sleeves are cloth
  rebuilt every frame by `Sew` and uploaded by `GpuMesh::stream`. Jacket and trousers are only rebuilt when the player looks
  down.

The arm is a single curve (`Arm`), from the shoulder to the wrist. It ends on the axis of the hand, so the sleeve never comes apart from the glove.
Looking ahead, the elbow follows the camera. Looking down, it goes back to the body (`carry`),
except with the Tin raised or while the cartridge goes in. In any case, the wrist bends at most about 40 degrees.
The field of view flattens the hand (`viewBasis`), and the sleeve gets the same flattening (`Sew::squash`).

The hands are in `src/hands.cpp`. Each pose (`HandPose`) is a distance field turned into a mesh when the game opens.
The fingers close until they touch the object. For a new pose, describe in `grasp` the object (`solid`), the position of the wrist
(`at`) and where the thumb rests (`thumb`). The thumb phalanges are oval (`oval`), with the nail facing away from the object. Whatever draws the hand multiplies the object's matrix by `handAt(pose)`.
To check a pose, select the item in a script of the automatic player and use `luva 3`: it fails if the item goes more than 3 mm into the glove, or does not touch it.
The crystal uses its real shards as `solid` (`crystalShards`), and stands in the open hand (`HAND_CUP`). For the crystal, the pot and the brush, `settle` finds where the thumb rests and which way its joint bends.

The body sits behind the eyes (`bodyBack`), a little more when the field of view is wider. The head only exists for the
outside photos of the command `vista`.

The player's shadow uses no map. `Game::poseBody` builds the body with up to 20 capsules, and `bodyVis`, in `FS_LIGHT`,
tests each point against them in the direction of the light. It applies to the sun and to the five lamps that light the body the most.
`DynItem::own` marks what belongs to the player: 1 for the legs, which only receive shadow from the torso up, and 2 for the
hands and the Tin, which receive none.

### Special lights

- **Sirens** (`Build::siren`): `cosO` below -1.2 tells `lightAtt` that the light shines all around and is stronger
  where the reflector points. The spinning dome is `P_BEACON`. The cage is `P_GUARD`, with no shadow, so it doesn't streak the walls.
- **Flashlight** (`Light::lamp`): `lampBeam` draws the beam, with a strong core and a soft edge. `Renderer::lampShadow` redoes its
  shadow map every frame, only while it is on. `Game::lampStep` raises the hand, presses the button and only then
  turns it on. It also makes the beam lag behind the gaze and measures the distance to the target, to weaken it up close.
  `Game::lampLights` puts a weak light at the point hit, which plays the part of bounced light.

The image filter is in `FS_FINAL`, after the color correction. Blocks and lines always have a whole
number of pixels, so they don't form waves on the screen. `FrameFx::fine` goes to 1 when there is something to read, and removes
the blocks and the dithering.

All the shaders are in `src/shaders.hpp`. An error in them appears in the terminal when the game opens.

## Performance

The target is to stay under 5.5 ms per frame at 1920x1080, the time of a 180 Hz monitor.

- `MeshData::split` divides the era into pieces, larger ones far from the Station, and `Renderer::drawChunks` only
  draws those that appear on screen.
- The lamps' shadows are only redone near what has moved (`EraGpu::moved`).
- The sun's shadow map covers the whole valley. When something moves, only that is drawn again, over a kept copy of the map with everything that stands still (`Renderer::sunMap`). Whatever moves on its own must say so in `EraGpu::moved` at every step, or its shadow stays behind and the object looks as if it floats: that happened to the car of the arrival.
- When the state changes, the era is rebuilt in another thread (`Game::make`) and uploaded to the GPU in parts
  (`Game::pumpBuild`). The indirect light uses fewer threads during play (`gentle`).
- `Renderer::pace` keeps the GPU from piling up frames, and `Pace` (`src/pace.hpp`) smooths the time between them. Below 20 frames per second the rules take two or three steps for each picture (never more than 50 ms at a time), so a slow computer shows fewer pictures but the game keeps its speed; only below 7 does it slow down. The counter (`Game::clock`) measures the real time between two pictures.
  Without this the game stutters when the FPS is not limited, even with a high average.

To measure, use `perfil`, `cadencia`, `percurso` and `refazer` in the automatic player.

### What the picture costs

Almost all the time goes into painting pixels: at 640x360 a frame takes a fifth of what it takes at 1920x1080, and the triangles hardly count.

- **What is hidden is not painted.** A material with holes only knows whether it covers a point after running its shader, so the GPU cannot
  skip what is behind it. `MeshData::split` keeps the pieces of each kind apart (`ChunkKind`): the solid ones go in `sSolid`, which has no holes and tests
  the depth first; the leaves first mark only where they are (`sShadow`) and are painted afterwards (`sLeaf`). It is the same shader three times,
  with the constant `KIND`. A new material with holes needs its own kind.
- **Dust, moss and puddles** read their noise only in the eras that have them (`uAge`).

### Performance mode

`Config::perf` overrules the graphics options (`Game::applyGfx`, `ruled` in `src/ui.cpp`), and `Renderer::setLite` rebuilds the shaders of `Renderer::buildMain` with
the constant `LITE` on. The look has to stay the same, so `LITE` only takes fewer samples of the same things:

- one reading of the noise less per surface, no drops at rest on what is wet, and one ring instead of three on the puddles;
- fewer shadow samples, always in the same places. With no noise there is nothing to average, so the TAA pass does not run;
- the fog at a quarter of the resolution and in 5 steps;
- the Tin's screen and the other era on it are not redrawn at every picture (`Game::render`).

`Game::innerScale` gives the 3D at most the pixels of 1280x720, and `Game::adapt` takes three steps down from there while the game cannot reach 40 pictures
per second. If not even the last one helps, the delay is somewhere else and it goes back to the first. It starts on when `gpu::weak` knows the card is built into a processor and nobody
has chosen yet (`perf -1`).

Time per frame on a Radeon RX 6650 XT, average of eight views, with the image filter off:

| | 1920x1080 |
|---|---|
| everything at the lowest, before any of this | 3.0 ms |
| everything at the lowest | 2.1 ms |
| performance mode | 0.95 ms |
| performance mode, smallest size | 0.57 ms |

### Laptops with two graphics cards

On Windows, two exports in `src/main.cpp` ask the drivers for the fast card. On Linux there is no such thing, and OpenGL goes to the card
in the processor, so `src/gpu.cpp` reads the list of cards of the kernel and, when the screen hangs from the weaker one, tries the ways to the other:

- NVIDIA's driver: `x11` (also through XWayland, the way its manual describes), then `wayland`. Cards drawn by Mesa: `DRI_PRIME` with the address of the card.
- `gpu::right` checks that the card in use is the one asked for. If it is not, or if there is no window, `gpu::next` starts the program again
  on the next way: the OpenGL libraries choose the driver once per process. The last way is always `off`, whatever the system gives.
- `gpu.txt`, in the folder of the save, keeps the way that worked. A way that took the game down stays there as `try` and is skipped the next time.
  The line only counts for the same card and the same driver version.
- Whoever has already chosen with `DRI_PRIME`, `SDL_VIDEO_DRIVER` or `__NV_PRIME_RENDER_OFFLOAD=0` is left alone.
- To test it without such a laptop, point `CRONOLATA_PCI` to a folder that imitates `/sys/bus/pci/devices`. It has never run on a real NVIDIA card here.

### Loading

A slow laptop must reach the menu in a few seconds, on the first run too: nothing is kept on the disk from one run to the next.

- The opening (`src/intro.cpp`) covers most of the wait: a card with the maker's mark, one with the warning about flashing lights and one that
  recommends headphones. `OPEN` has the seconds of each, `mark` draws the mark, and the name and the texts are in `Game::drawIntro`. It runs in the
  mode `G_LOADING`, with `introCard` from 1 to 3, and the menu waits for it even when everything is ready. No key, click or button skips it: in this mode the game ignores them all.
- The tune of the first card is `Audio::makeSting`, the first thing the sound thread makes. It follows the music volume. The chord falls
  when the star opens: change `STAR` and `hit` together.
- Nothing in the loading may wait for another thread, or the opening stutters: a step that is not ready is asked for again on the next frame,
  and the eras go to the GPU in slices.
- `Game::loadStep` does one step per frame. The parts, the pictures and the five eras are made at the same time, in other threads;
  only the upload to the GPU happens in the main one. The eras come after the textures, because `legible` reads what is written on them.
- The menu opens when the era it starts with (2089) has its light. The others are lit behind it, and `Game::menuStep` skips
  an era with no light yet (`Game::lit`). Whoever asks to play before everything is ready waits on the loading screen (`Game::start`).
- `bakeGI` traces its rays once and keeps what they found (`Hit`); the two bounces only look up the light of the pass before.
  The tree is built by several threads and tests four boxes or four triangles at a time.
- `Canvas::poly` measures distances only next to the edges. Do not go back to measuring every edge for every pixel: a mountain range
  in the calendar took five seconds.
- Automatic tests wait for all the eras. With `--rapido` they load as the game does, which is what `tests/carga.txt` needs.
  `taskset -c 0,1 ./cronolata ...` shows how a weaker processor does.

## Style

1950s retrofuturism: simple, rounded shapes, enamel-sign colors, wear
according to the era. It does not aim for photorealism.

- **A green screen belongs only to the Chrono-Tin.** It draws on `d0`, with `Draw2D::term` on, and it is the only one
  that goes through the tube filter in `src/shaders.hpp`.
- The devices of the Station are drawn in `Game::drawStation`, with paper, enamel and brass.
  `Game::drawFaces` paints the same panels idle, for whoever looks from afar, whenever the state changes.
- A new device needs an `ST_`, a texture `T_I_` and a row in `drawFaces`.
- Curved surfaces, like the bodywork of the car, use `Props::skin`: a function that returns the point
  for each (u, v). If the piece comes out black, its side is inverted: change `flip`.
- Trunks, branches and roots use `MeshB::limb`, a continuous tapering tube. Stacked cylinders leave gaps at the joints.
- After changing a model, photograph it up close with the command `retrato` of the automatic player.

## Sound

Apart from the speech (see [Voices](#voices)), there are no audio files. `makeFx`, `makeAmb` and `makeTracks` generate everything when the game opens. Each effect
has four variations, so that steps in a row don't sound the same.

The footstep follows the exact floor under the foot: `floorAt`, at the end of `src/world.cpp`, returns linoleum, tile,
wood, carpet, metal, concrete, stone, soil or grass, and says whether there is rubble or leaves on top.
`Game::footfall` plays the sound. `Game::stepPh` counts the steps and drives the sound, the camera sway and the feet,
so all three go together. Whoever changes a floor in `buildEra` must change `floorAt` too.

The step on tile has a generator of its own, `tileStep`: filtered noise, with no pitched note, with heel, rolling sole, toe
and the room's short echo. `TILE_SHOES` holds four options and `TILE_PICK` says which one the game uses; `./cronolata --passos FOLDER`
writes all four for comparison.

Tapes, films and videos have a noise under the voice that does not stop between lines: `reels`, made in `makeAmb` and turned on by `Audio::reel`.
The music stops while one of them plays and comes back when it ends, both in about a second: `Game::song` chooses it, and `Game::recording` says whether something is playing.

A tape can play in two places, and `tapeHere` says which. On a recorder of the scenery, `Game::listen` works out every frame how strong its voice
arrives, from which side and how much treble the walls let through (five rays, so that a door frame covers it little by little), and `Audio::place`
applies the three to the speech and to the hiss under it. Under 5% the music comes back; the tape goes on, and is heard again by whoever returns. On the Tin nothing
changes with distance, because it goes along; its screen shows bars that follow the voice instead, on every page and also lowered.

After changing sounds, run `./cronolata --som som.wav`. The command warns if anything came out silent
or clipped, or if the noise of a recording gets too close to the voice, or if a recorder far away, to one side or behind a wall does not sound like it, and writes a sample to listen to.

## Voices

Everything someone says with a name on the caption is heard: tapes, films, radio, loudspeaker and V.A.L.D.I.R. The voices speak only English, like
everything else in the world of the game; the captions follow the language of the menu. The thoughts of the player, without a name, are silent.

The people are read by [Drama 3](https://huggingface.co/fishaudio/drama-3), V.A.L.D.I.R. by [Qwen3-TTS](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign), the loudspeaker of the siren and the speaking clock by
[Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M). None of them goes into the game, only the recordings: `src/voices.bin`, 16 kHz in four bits per sample, which
`src/speech.cpp` puts inside the executable, finds by the English text and unpacks when the line begins.

**After changing or adding a spoken line** in `src/lang_en.cpp`, record it. Everything downloaded stays outside the repository.

- **People:** download a build of [llama.cpp](https://github.com/ggml-org/llama.cpp) with speech and the two files of [Drama 3 in GGUF](https://huggingface.co/LattifAI/Drama-3-GGUF), then start
  `llama-server -m drama3-4bpw-k256.gguf -mm mmproj-drama3-q8_0.gguf -ngl 99 --n-cpu-moe 38 -c 4096 -np 1 -fit off --port 9931`. With 8 GB of video memory, fewer than 38 layers in the processor's memory make the graphics card give up. Write the new take
  and its cuts in `tools/scenes.json` and run `python3 tools/voices.py people http://127.0.0.1:9931`. Without the address, it only mixes the scenes again, in seconds.
- **V.A.L.D.I.R.:** build `qwen-tts` from [qwentts.cpp](https://github.com/ServeurpersoCom/qwentts.cpp), with its `buildcpu.sh`, and download `qwen-talker-1.7b-voicedesign-Q8_0.gguf` and
  `qwen-tokenizer-12hz-Q8_0.gguf`. Then `python3 tools/voices.py qwen build/qwen-tts TALKER.gguf TOKENIZER.gguf`.
- **Loudspeaker and clock:** download the shared Linux build of [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) (`sherpa-onnx-v2.0.4-linux-x64-shared.tar.bz2`) and the voices (`kokoro-multi-lang-v1_0.tar.bz2`,
  in the `tts-models` release); call the folders `$P` and `$M`. `g++ -std=c++20 -O2 tools/speak.cpp -I$P/include -L$P/lib -lsherpa-onnx-c-api -Wl,-rpath,$P/lib -o build/speak`, then
  `python3 tools/voices.py kokoro build/speak $M`.
- `python3 tests/vozes.py` says whether any line has no recording.

`tools/voices.py` needs ffmpeg and a C++ compiler. It finds the lines by itself, in the source code, and `--list` shows who says what. Only what is missing is read; the recordings stay in `build/voices`, outside the repository: `takes` and `cast` are the people's, and without them their scenes cannot be mixed again.

**People.** They act scenes, not lines. `tools/scenes.json` has what was read (`takes`) and what the player hears (`scenes`); the head of `tools/scenes.py` explains each field. What makes them sound like people:

- **One take for the whole scene**, or for everything a person says in it. Lines read one by one came out as different people with the same rhythm.
- **Sentences people would say**, joined, with an "uh" or a repeated word here and there. A list of short sentences sounds dictated, whatever the cue asks for.
- **A voice described in words, when copying fails.** Nearly all the readings of Iris and Nancy that copied a sample sounded robotic, and nearly all the ones the model made up from a description sounded like people. With `"cast": null` each
  reading is a new voice, so everything the person says in the whole game has to be in the same take: `iris` goes from the laboratory of 1954 to the accident of 1977, with a cue for the mood in front of each line.
- **Written pauses and second thoughts** (`[pause]`, "count... count the seconds"), at the pace of someone thinking. Shortening the pauses or playing the sample faster to sound lively gave a voice "at double speed".
- **A sentence before the first line**, cut off afterwards (Fairfax asks everybody to keep smiling): the voice arrives in the scene already in the mood.
- **Cues in brackets**, few and contained. "Whispering", "afraid" or "calling" on their own turn the voice thin.
- **The voice copies the pace of its sample**, not only the timbre. Fairfax dragged his lines until his sample was played 1.35 times faster, at the same pitch (`fairfax_brisk`).

The sampling cannot be adjusted: llama.cpp fixes it for this model, at the values of the model card, and ignores the ones in the request.

A take is chosen by ear, never by measurement: takes with better numbers for pace, melody and breath have sounded worse. So are its cuts: seconds inside the take, and the silence before each line (`gap`), which is what makes one person interrupt another. A cut has to begin and end in silence, or it eats the start of a word.

`tools/scene.cpp` puts the lines of a scene in one room, in front of one microphone, with what goes on around (siren, party, crowd, wind), and only then passes everything through the machine that recorded it: tape, film, radio or intercom, with its faults.
`tools/travel.cpp` is the noise of the Crono-Lata travelling, for the night of 1954; it repeats the formulas of `S_CHANNEL` and `S_WARP` in `src/audio.cpp`. The hiss of the reel is not in the clips: the game adds it (`Audio::reel`).

The scene is then cut into one clip for each caption, with the silences inside, and `src/voices.bin` says when the voice of each one stops (`speech::talk`). Each clip goes on for `speech::JOIN` under the next, so that the background has no holes.

**V.A.L.D.I.R.** is read with no feeling at all (`FLAT`) and said again by `tools/robot.cpp`, a talking machine of the seventies that keeps the sounds of the words and replaces the voice with a buzz on fixed notes.
`ROBOT` has the speed, the notes and the treatment for each era.

The distortion of the loudspeaker, the speaking clock and the director's intercom is in `HORN`, `WIRE` and `DESK`, and the faults of V.A.L.D.I.R.'s recordings in `wear`: the reel that drags, holes, lost treble and static. None is
longer than a syllable, so that the words survive. `RECORDED` says which lines of V.A.L.D.I.R. are heard from a tape, a video or the intercom. Changing any of these, or `ROBOT`, does not need the voices to be read again. A name that Kokoro's dictionary lacks stops the tool, and goes into `SAY` with its phonemes.

A sentence put together from parts is recorded in parts. For V.A.L.D.I.R.'s card, `speech::pieces` cuts it at the quotes; the speaking clock on the radio joins its words
one by one. Use `Game::sayf` for a spoken sentence with `{}`.

A screen opened on top of a line, such as a note or the pause, stops the caption and the voice. When it closes, `Game::lineVoice` starts the voice again from where the caption is, so a line may open a screen right after `say`.

## Discord

The player's profile shows a line of text, the time since the game was opened and the icon. `Game::presence` gives the text, and an empty one takes
the game off the profile: that is what the option does. It shows the year and nothing else, so as not to give away a discovery; the ending also says 2089.

`src/discord.cpp` talks to the Discord app of the same computer through its local channel, a named pipe on Windows and a socket on Linux, with no
library. It has a thread of its own, looks for Discord every 15 s and never makes the game wait. Changes of text go at most one every 4 s, because Discord drops
the ones above five in 20 s.

- `DISCORD_APP`, in `src/discord.hpp`, is the "Application ID" of the game at <https://discord.com/developers/applications>. The name written there is
  the one the profile shows. The number is public. While it is empty, nothing is sent.
- The picture is `packaging/discord.png`, read by Discord from the `master` branch on GitHub: moving the file or the repository means changing `ICON`.

The automatic player never connects by itself. `tests/discord.py` opens a pretend Discord and checks the texts, the interval between them and the option.

## Automatic player

`--teste SCRIPT` plays with no window and no sound. It walks with the movement keys, goes around the real collision and aims
before using, so it catches locked doors, objects out of reach and puzzles with no way out.
At the end it says how many commands worked and how many failed.

The commands are Portuguese words; the first column shows them as they are typed.

| Command | Effect |
|---|---|
| `novo`, `continuar` | starts or loads the game |
| `abertura` | plays the opening from the start; `conferir cartao n` checks which card is on the screen, 0 when it is over. The tests start without it |
| `ir x z tolerance` | walks to the point |
| `barrado x z` | walks straight for three seconds and fails if it reaches the point |
| `longe x z r` | fails if the player is less than `r` meters from the point |
| `rodear x z radius` | walks into a round object from 32 sides, head-on and at an angle; fails if the player stops before touching it or gets inside |
| `atravessar year [list]` | sweeps the whole building in that era (1 is the repaired 2089) and fails if the player can walk through something with a body, from the shin to the chest; leaves, dry twigs and what glows do not count. With `list` it only prints everything it finds, with place, size, material and color |
| `cruzar [list]` | in the repaired 2089, fails if anything from `src/future.cpp` goes through what was already there or through its own glass, or if something is in the way of the train, of the flying watering cans or of the globe in the lobby; what stands on the ground may enter the soil. With `list` it only prints what it finds |
| `segurar key seconds` | holds a key down; with `--controle`, a button |
| `virar dx dy` | moves the mouse, in pixels |
| `olhar x y z` | aims at a point |
| `usar text` | uses the interaction whose label contains the text |
| `mao name` | selects an item with its number, or with RB on the controller: `muda`, `semente`, `celula`, `cristal`, `fio`, `fusivel`, `vistos`, `junta`, `cartao`, `pincel`, or `nada` for the empty hand |
| `largar` | drops the selected item |
| `achar name` | walks up to an item on the floor of the current era and aims at it, by its name in `mao` |
| `naomira text` | fails if the label under the aim contains that text |
| `roda n` | turns the mouse wheel by `n` notches, positive up; less than one is what a touchpad sends |
| `rotulo text` | fails if the label under the aim is not that one, in Portuguese. A label built from pieces, such as the seedling ones, comes out in the language of the run: write both, separated by ` \| ` |
| `mexer year` | aims at and uses every object that can be examined or turned on in that era; fails if any does not respond |
| `saltar year`, `saltar_nao year` | jumps, or checks that the jump is refused |
| `tecla A B ...` | presses keys |
| `clicar x y` | clicks on a point of the screen, 1080 high |
| `modo name` | opens `menu`, `pausa`, `config`, `teclas`, `bloco`, `creditos` or `play` |
| `botao A B ...` | presses controller buttons: `A B X Y LB RB LT RT L3 R3 VIEW MENU CIMA BAIXO ESQ DIR` (the last four are up, down, left and right) |
| `eixo number value seconds` | holds a stick (0 and 1 left, 2 and 3 right); with negative seconds, it does not release it |
| `conectar`, `desconectar` | connects or removes the virtual controller |
| `erguer`, `calibrar`, `baixar` | raises, calibrates and lowers the Tin; the first two wait for the cartridge to finish going in |
| `hackear`, `circuito`, `aneis a b c` | solves the puzzle of the open screen |
| `alavancas k…`, `aneis a b c` | at the command desk, only with the arrows and ENTER: pulls the levers in that order (1 ALPHA, 2 BETA, 3 GAMMA) and turns the stopped rings to those positions |
| `requisicao m`, `cartao t s` | fills in and sends the requisition (material, by its position in the list, from 0); punches and takes the card (task and room, as numbers); with one more word at the end, it does not wait for the animation |
| `gaveta n`, `borne n` | opens drawer n (0 to 19) or connects the wire to terminal n (1 to 6) |
| `filme n`, `plano n seconds` | opens a film and goes straight to a shot, to photograph it |
| `mirar year` | lists the interactions of that era that have no spot from which they can be used |
| `conferir field value` | fails if the field (of the `State` or of the interface) does not have that value; `parede` tells whether the wall of the director's office is whole in 2240; `icone` is the button drawn in "Use" (-1 on the keyboard); `bolsos` is how many items the bar shows; `item` is the position of the selected one in the bar and `mao` is `State::hand`, both 0 with the hand empty; `chao` is how many dropped items lie on the floor in the current era; `perfurando` tells whether the card is still coming out; `trilha` is the music that is on (`Track`, 0 = none); `vaso1` to `vaso4` tell whether the plant is on the greenhouse bench |
| `entre field low high` | the same, for a value that may vary: `ouvido`, `lado` and `nitido` are the strength, side (-100 to 100) and treble with which a recorder arrives, in percent; `tocando` is the tape playing (-1 none) and `grupo` the group open in the archive |
| `estado field value ...` | forces a state, to test a section |
| `gravado field value ...` | writes the save by hand, to test a save from an old version with `continuar` |
| `preferencias field value ...` | writes the settings file by hand and loads it, to test an old one |
| `telas own w h w h ...` | replaces the monitor by one with these resolutions, largest first; `own` is the position of its normal one, from 0. `conferir larguratela` and `alturatela` give the chosen one, and `largurapedida` is what goes to the file (0 = the monitor's own); `modotela` is 0 in a window, 1 in full screen and 2 in borderless; `escala` and `brilho` are those two options, and `largurareal` and `alturareal` the size the 3D is really drawn at |
| `foto name` | saves an image in the output folder |
| `piso year x z name` | checks which floor the game recognizes at that point |
| `raio` | moves the clock forward to the next strong lightning of 1977 |
| `chuva` | compares, every half meter of 1977, the rule that says where there is a roof (`Game::sheltered`) with where the drops really fall; fails if they disagree. `conferir molhada` is how wet the Tin is, in percent |
| `corpo year x z turn distance turn tilt name` | photographs the player's body from outside, standing still |
| `vista distance turn tilt name` | photographs the body from outside as it is at that moment, walking or not |
| `idioma en`, `idioma pt` | changes the language; `conferir idioma n` tells which one is in use (0 Portuguese, 1 English) |
| `trecho text` | fails if Read is not open with that text; `leitura` prints everything it shows. `conferir lendo` and `conferir placa` tell whether it is open and whether there is a sign at the center of the screen |
| `campo n` | changes the field of view |
| `pes mm` | fails if, since the last `pes`, the supporting foot slipped or the leg fell short by more than that |
| `retrato year x y z distance turn tilt fov name` | photographs a model up close, with no hand or interface |
| `trilho year x y z yaw pitch fov x y z yaw pitch fov seconds [1]` | glides the camera from one place to another, with no hand or interface; `1` starts and stops softly. With 0 seconds it only puts the camera at the start and lets the light settle |
| `limpo [0]` | takes all the text off the screen and gives the camera back to the player; `0` brings the text back |
| `gravar file` | from here on, writes every frame to a file or a named pipe, raw RGB and upside down, 60 per second; with no file, stops |
| `estudio turn tilt fov exposure name` | photographs the Chrono-Tin alone, on a transparent background, with the lights of `studio` (`src/bot.cpp`); needs a square `--tamanho` |
| `lata x y [clique]` | moves the mouse pointer to a point of the Tin's screen (640 x 480); `arrastar x y` instead of `clique` holds and drags |
| `lata ondas` | calibrates by dragging the bars with the mouse |
| `filtro n` | changes the image filter, from 0 to 3 |
| `ajuste name value ...` | changes any setting, by its name in `config.txt` (the tests ignore the file itself) |
| `discord id` | connects with that Application ID, the first time, and fails if the current text does not arrive in 10 s; only for `tests/discord.py` |
| `medir` | measures the time per frame |
| `perfil` | measures each stage of the drawing, and counts the triangles. It waits for the GPU between stages, so the sum is more than a real frame: compare stages with it, and whole frames with `medir` |
| `ritmo fps seconds` | pretends the computer reached that many pictures per second, for the performance mode |
| `cadencia n` | measures the interval between n frames, as the player feels it |
| `percurso x z x z ...` | walks straight through the points and reports the worst frame and where it happened |
| `refazer year` | rebuilds an era in the background and measures the worst frame |
| `mapa year` | lists the collision boxes (`C`) and the interactions (`A`) of the era |

With `--controle`, SDL creates a virtual controller, and the automatic player walks, aims the Tin, solves the
panels and jumps with it. `tecla` with arrows, Enter, Esc and numbers also becomes a button.

The scripts run in Portuguese. With `--idioma en` at the end, they run in English, and the test fails if untranslated text appears.

The test uses the output folder for its saves, so it does not touch the player's own game.

## Trailer

`python3 tools/trailer/make.py OUT.mp4` makes the trailer from nothing, without opening a window: the automatic player films each shot of `SHOTS` with
`trilho` and `gravar`, `tools/trailer/music.cpp` makes the sound, and ffmpeg cuts the shots and writes `TEXTS` over them.

- Everything is counted in beats, 104 per minute. The parts of the score begin at the beats in the `enum` of `music.cpp`, and the shots have to add up to them.
- The score is the theme of the game played by its own instruments. The effects, the ambiences and the voices are the ones of the game too.
- The shots stay in `build/trailer`. After changing one, film only that one: `make.py OUT.mp4 build/trailer --film robot pot`.
- It shows no solution: no crystal in the hand, no shutdown board, no ending. Keep it that way.

## Posters and magazines

Printed matter is drawn larger than the texture and then reduced, so thin strokes and letters stay clean: posters at 1024 x 1208,
covers at 480 x 640. The tools are in `src/prints.hpp`, in `namespace ink`:

- `letters` writes a text in several layers of ink (`Coat`): each one with its color, how much it swells the letter, and an offset that
  can be repeated to give it depth. `Type` has the font, size, slant, turn and arc. `fit` is the widest the text can be: a longer
  translation narrows the letters instead of leaving the sheet.
- `over` paints an area point by point; `blob`, `stroke`, `ball`, `leaf` and `sky` are the usual shapes; `paper` adds grain and folds.
- `within` keeps a drawing inside a shape, such as the shadow on a face or the pattern of a scarf.

A new poster needs an `id` in `src/textures.hpp`, a function, and a line in `isPoster` and `paintPoster`. A new cover replaces one of the twelve
in the table of `paintCovers`. New texts need a pair in `src/lang_en.cpp`, as always.

They take a few seconds of processor time, so `makePictures` (`src/textures.cpp`) paints them in the background while the rest of the
game loads. Read needs only the words, which must be ready earlier: with `justText` on, the same functions run without painting. That is why
the slow parts of a poster are inside `if (!justText)`; the calls to `letters` must stay outside it.

The posters are part of the puzzles. In OPERATOR!, the needle in the red and the lit lamp have to stay visible, and the lamp is the only green on the
sheet. The clock of THE RIGHT TIME, the rocket of TOMORROW and the small print of FRIENDLY ATOM are mentioned when the player examines them.

## Fonts

`src/font_data.inc` is generated by `tools/bake_font.cpp` from three fonts:

| Font | Function | Where it appears |
|---|---|---|
| JetBrains Mono Bold | `fontMono` | only on the Chrono-Tin's screen |
| Noto Sans Black | `fontDisp` | titles and signs |
| Noto Sans Medium | `fontUi` | menus, captions, papers and panels |

A letter missing from a font, such as the arrows, comes from JetBrains Mono.

Posters and magazines have three more, in `src/font_print.inc`, made by the same tool with `--print`. They only have letters, digits and
a few marks, enough for Portuguese and English:

| Font | Function | Used for |
|---|---|---|
| Noto Serif Display Black Italic | `fontSwash` | brands and slogans |
| Noto Serif Black | `fontSlab` | heavy titles |
| Noto Serif Display Medium | `fontRoman` | elegant titles |

The license is in [licencas/OFL-fontes.txt](../licencas/OFL-fontes.txt).

## Packages and releases

The downloads are made on GitHub's servers by `.github/workflows/packages.yml`, for Linux and Windows, with SDL inside the
executable. The workflow builds the game, plays the short `tests/pacote.txt` on both systems, without a graphics card, walks through the
installer and only then keeps the files. To run it without publishing, use "Run workflow" on the Actions page.

To publish a new version:

1. Change the number in `project(cronolata VERSION ...)`, in `CMakeLists.txt`. The game (corner of the main menu), the .exe and the installer read it from there.
2. Review `packaging/release-notes.md`.
3. Commit, and push a tag with the same number, such as `v1.0.1`. The workflow creates the release, and the buttons of the
   README always point to the latest one, by the names `Cronolata-Setup.exe` and `Cronolata-x86_64.AppImage`.

| File | What it does |
|---|---|
| `packaging/icon.py` | cuts the icon from photographs of the Chrono-Tin and writes the .png, the .ico, the Discord picture and `src/app_icon.hpp` |
| `packaging/icon.txt` | script of the automatic player that takes those photographs; `photo.png` and `photo-small.png` are the current ones |
| `packaging/windows/discord.ps1` | plays with a pretend Discord on Windows |
| `packaging/art.py` | draws the installer's pictures and the download buttons |
| `packaging/windows/cronolata.iss` | the installer, for Inno Setup: pages, folder, shortcuts and languages |
| `packaging/windows/check.ps1` | goes through the installer, opens the installed game and removes it, with pictures of each page |
| `packaging/windows/cronolata.rc.in`, `cronolata.manifest` | icon, version and settings inside the .exe; the manifest makes file names UTF-8 |
| `packaging/linux/appimage.sh` | puts the executable, the icon and the licenses into the AppImage |

With `-DCRONOLATA_STATIC=ON`, SDL and the compiler's libraries go into the executable. This needs an SDL built as a static library.
