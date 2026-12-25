# Urban_Explorer

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

Urban_Explorer is a Windows port of GRIDLOCK '02 from Bijan Bowen’s Claude Opus 5.6 test. It retains the original save folder and file format.

## Manhattan world files

The game generates the city from C++ at startup. [Urban_Explorer.cpp](Urban_Explorer.cpp) includes the following source files at compile time. Rebuild after editing them.

| File | Contents |
| --- | --- |
| [map.inc](worlds/manhattan/map.inc) | Districts, dimensions in metres, road network, lanes, signals, blocks and population settings |
| [world.inc](worlds/manhattan/world.inc) | Procedural meshes, signs, building and prop placement, collision shapes and tile streaming |
| [missions.inc](worlds/manhattan/missions.inc) | Cast, 12 story jobs, prerequisites, start positions, rewards, dialogue, mission stages and side jobs |

In the map, x points east, z points south and y points up. 47th Street is at z = 0.
The two population settings at the top of the map default to 0.5. Set either to 1.0 to restore the original targets.
`TRAFFIC_SHARE` scales normal road traffic and parked civilian cars. `PEDESTRIAN_SHARE` scales both nearby and distant passers-by.
Actual counts vary by location, time and events. Police and scripted mission spawns retain their own rules.

To edit a job, find its entry in `DEF` and the corresponding stage logic in `Missions::script`.
Keep the order of `DEF` stable because mission prerequisites and saves use numeric IDs.
The world files are source modules. Player starting positions, pickups, map rendering and some other city-specific logic remain in the main file. Switching cities at runtime would require a loader.

## Run it on Windows x64

Open `build\Urban_Explorer.exe` after building. Keep the DLLs in the same folder.
The graphics driver must support OpenGL 4.1 core. Press **F11** for full screen.
Progress is saved in `%APPDATA%\GRIDLOCK 02\save.txt`.

### Build from source

In an MSYS2 UCRT64 shell, install the compiler and libraries with

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{gcc,sdl3,glew,cairo}
```

From PowerShell in this directory, run

```powershell
.\build-windows.ps1 -Bin C:\msys64\ucrt64\bin
.\build\Urban_Explorer.exe
```

Omit `-Bin` for the local toolchain in `%LOCALAPPDATA%\GridlockBuild\ucrt64\bin`.
The script copies runtime dependencies into `build`. Close the game before rebuilding.
SDL3 handles input, window management and sound. Cairo uses Windows fonts for
signs and menus, so lettering can differ from the Mac version.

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

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |

On macOS, progress is saved in `~/Library/Application Support/GRIDLOCK 02/save.txt`.
