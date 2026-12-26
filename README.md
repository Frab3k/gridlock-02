# Urban_Explorer - Powisle and Manhattan

Windows starts on the Vistula. Follow the marked entrance on Zajecza, climb the internal stairs at Elektrownia Powisle and observe the opposite sidewalk. Switch to Manhattan in the main menu. See [the editor guide](EDYTOR.md) for map data and editing controls.

## Manhattan campaign

Manhattan, October 2002. A photographer's negatives have disappeared. Follow a cab receipt, trace a courier, reconcile two clocks and identify the author of a forged demolition order. The rooftop surveillance assignment opens a five-case campaign.

Select **Open Case** or **Continue**. The first unfinished rooftop assignment starts automatically. Follow the gold marker on 46th Street, press **E** and hold **W** to reach the roof. Look down at the opposite sidewalk and press **B** for binoculars. Use the mouse wheel to zoom between 2x and 10x. Aim with the mouse and left-click to take a required evidence photograph. Press G then H to browse photos with A/D. After the case, G opens the album directly. Photos remain in the local profile across games. Keep the man marked in gold near the center of the screen for five seconds in total. The timer stops if you look away, lose sight of him or leave the roof. Open **G** to review your observations and identify the suspect.

In the following investigations, follow the gold marker. On foot, press **E** to examine evidence. **G** opens the notebook. After both entries are collected, choose a deduction with **W/S** and confirm with **Enter**. A wrong answer lets you compare the evidence again. Follow the next contact on the map after each case.

The Silent Courier includes a reconstruction on an Urban 24. Use **F** to mount the bike, hold **Space** and release to jump. Land on both wheels, then dismount to inspect the tracks. The 24-inch wheels use a radius of 0.3048 metres. The bicycle retains manuals, grinds and aerial tricks.

This branch builds on the Urban_Explorer port of GRIDLOCK '02 from Bijan Bowen’s Claude Opus 5.6 test. It keeps a separate save directory. Closed cases persist between sessions. An unfinished case starts over.

## Powisle stairwells

Use E at an entrance and hold W to climb the internal flights. At the roof exit, press E then S to descend. Short service ladders lead from flat roofs to raised service rooms. The local grid follows the river and bridge axes. The escarpment rises 20 metres to the west. The terrain parameters and stadium centre are in world.json.

## Manhattan fire escapes

Approach the bottom of a fire escape on foot and press **E**. Hold **W** to climb or **S** to descend. Release the key to pause safely. Press **E** at a landing to walk around. Press **E** again at the landing to reattach. Hold **W** through the landings to step onto the roof. Return to the top of the ladder and use **E**, then **S**, to climb down. **Space** jumps away from the ladder and normal fall damage applies.

## World data and engine

On Windows, the active files live under worlds next to the executable. The build copies only missing JSON files to preserve edits. The engine builds meshes from the data and procedural templates using the bundled picojson 1.3.0 reader. [Urban_Explorer.cpp](Urban_Explorer.cpp) includes the following source files at compile time. Rebuild after editing them.

| File | Contents |
| --- | --- |
| [map.inc](worlds/manhattan/map.inc) | Districts, dimensions in metres, road network, lanes, signals, blocks and population settings |
| [world.inc](worlds/manhattan/world.inc) | Procedural meshes, signs, building and prop placement, collision shapes and tile streaming |
| [missions.inc](worlds/manhattan/missions.inc) | Investigation stages, notebook input, contacts, bike challenge and side jobs |
| [cases.inc](worlds/manhattan/cases.inc) | Case order, prerequisites, locations, evidence, possible answers, solutions and rewards |

In the map, x points east, z points south and y points up. 47th Street is at z = 0.
The two population settings in population.json default to 0.5. Set either to 1.0 to restore the original targets.
`TRAFFIC_SHARE` scales normal road traffic and parked civilian cars. `PEDESTRIAN_SHARE` scales both nearby and distant passers-by.
Actual counts vary by location, time and events. Police and scripted mission spawns retain their own rules.

Each entry in `DEF` has a matching entry at the same index in `files`. The stage logic is in `Missions::script`.
Keep the order of `DEF` stable because mission prerequisites and saves use numeric IDs.
Each JSON campaign has five slots. Slot 4 opens the rooftop investigation. The other slots follow in order. Special Manhattan landmarks, street topology and the scripts behind the cases remain in C++.

## Run it on Windows x64

Open `build\powisle\Urban_Explorer.exe` after building. Keep the DLLs in the same folder.
The graphics driver must support OpenGL 4.1 core. Press **F11** for full screen.
Powisle uses the powisle subfolder. Manhattan progress is saved in `%APPDATA%\Urban_Explorer Detective\save.txt`.

### Build from source

In an MSYS2 UCRT64 shell, install the compiler and libraries with

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,sdl3,glew,cairo}
```

From PowerShell in this directory, run

```powershell
.\build-windows.ps1 -Bin C:\msys64\ucrt64\bin
.\build\powisle\Urban_Explorer.exe
```

Omit `-Bin` for the local toolchain in `%LOCALAPPDATA%\GridlockBuild\ucrt64\bin`.
The script copies runtime dependencies into `build`. Close the game before rebuilding.
SDL3 handles input, window management and sound. Cairo uses Windows fonts for
signs and menus, so lettering can differ from the Mac version.

### Check the campaign on Windows

After the Windows build, run these commands from PowerShell with the same UCRT64 compiler. Adjust the toolchain path if necessary.

```powershell
$compiler = "$env:LOCALAPPDATA\GridlockBuild\ucrt64\bin\g++.exe"
& $compiler -std=c++17 -O0 '-Wa,-mbig-obj' test-cases.cpp -o build\powisle\test-cases.exe -lSDL3 -lglew32 -lopengl32 -lcairo '-Wl,--stack,33554432'
$env:URBAN_TEST_CITY = 'powisle'
.\build\powisle\test-cases.exe
$env:URBAN_TEST_CITY = 'manhattan'
.\build\powisle\test-cases.exe
```

The test initializes the game in a hidden OpenGL window, checks fire escape traversal, zoom limits, photo capture, album reload, surveillance and steering, moves the player to each clue, simulates airborne and landing states and checks both rejected and accepted answers. It leaves player saves untouched.

### Check all fire escapes on Windows

Use the same compiler and libraries as the campaign test. The sweep streams every non-water tile, climbs and descends every generated escape, and checks body clearance, support at landings and reattachment on the roof. It exits with a nonzero status on failure.

```powershell
& $compiler -std=c++17 -Og '-Wa,-mbig-obj' test-escapes.cpp -o build\powisle\test-escapes.exe -lSDL3 -lglew32 -lopengl32 -lcairo '-Wl,--stack,33554432'
.\build\powisle\test-escapes.exe
```

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `Urban_Explorer.cpp` and run

```sh
clang++ -std=c++17 -O2 Urban_Explorer.cpp -o Urban_Explorer \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./Urban_Explorer
```

The game uses macOS frameworks and needs no extra assets or libraries.

## Controls

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around on foot or in a vehicle |
| B | Toggle binoculars on foot or change the radio station while driving |
| Mouse wheel | Adjust binocular magnification |
| Y | Music control |
| W / S in vehicles | Accelerate, brake and reverse |
| A / D in vehicles | Steer with progressive input |
| V | Look back |
| F | Get in or out of a vehicle |
| G | Open or close the notebook |
| W / S, Enter | Choose and submit a deduction |
| Space | Jump, charge a bunny hop or use the handbrake |
| Ctrl + W | Sprint forward |
| Shift | Sneak near ledges, manual or wheelie |
| C | Cycle first person, far and chase or shoulder views |
| E | Inspect evidence, talk or shop |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |

On macOS, progress is saved in `~/Library/Application Support/Urban_Explorer Detective/save.txt`.
