# Laser Escape Room

An immersive first-person 3D optics puzzle in OpenGL (fixed-function pipeline, C++17).
CS373IA Computer Graphics and Virtual Reality - Lab mini project.

> *The lab's power has failed. Redirect the emergency laser to the sensor to restore power and unlock the exit.*

The game is also an **optics trainer for school students**: the player learns the law of reflection (angle of incidence = angle of reflection) by turning real mirrors and watching the beam follow.

## The two levels

**Level 1 - Emergency Power.** A laser on the west wall must reach a sensor on the east wall, but a pillar blocks the straight path. Turn the two mirrors until the beam goes around the pillar and lights the sensor. The door opens; walk into the exit.

**Level 2 - Recalibration.** A network lab. A beam splitter divides the laser into two beams, and each beam must reach its own node. Use **T** at the terminal and answer a reflection question to switch the laser on, then slide (**Z / C**) and turn (**Q / E**) the two rail mirrors until both nodes stay lit for half a second. There are three cases with a different laser aim each; **R** resets only the current case.

Choose the level on the title screen (click a button, or press 1 / 2).

## Requirements

- Windows 10 or 11 with a GPU that supports OpenGL (developed on an Intel UHD GPU)
- C++17 compiler (Visual Studio Build Tools with "Desktop development with C++")
- CMake 3.20 or newer
- Git (CMake uses it to download GLFW)
- Python 3 (only to regenerate the sound files: `python tools/gen_sounds.py`; the generated WAVs are already in `assets/sounds/`)

## Build and run (PowerShell)

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\laser_escape.exe
```

`--level2` starts Level 2 directly (a development shortcut).

Run the tests:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

All 8 test programs should pass.

## Controls

| Input | Action |
|---|---|
| Mouse | Look around |
| W A S D | Move |
| Q / E | Rotate the mirror under the crosshair by 5° (hold to repeat) |
| Z / C | Slide the mirror under the crosshair along its rail (Level 2) |
| T | Use the terminal when you are close to it (Level 2) |
| 1 / 2 / 3 | Answer the terminal question (Level 2) |
| F | Toggle flashlight |
| R | Restart the level (Level 2: the current case) |
| P | Pause |
| H | Help (controls and the law of reflection) |
| Left click | Capture the mouse again after Esc |
| 1 / 2, click | Title screen: choose Level 1 or Level 2 (Enter = Level 1) |
| Enter or right click | Close the explanation window after a solve; after the ending: back to the title screen |
| F3 / F4 | Debug overlay (shows frame rate) / debug drawing |
| F11 | Full screen on / off |
| Esc | Release the mouse; press again to quit |

## How it is built

Everything is drawn with the fixed-function OpenGL 1.1 pipeline (no shaders, no GLU, no GLM). The perspective and look-at matrices are written by hand. All 3D objects are made in code from primitives (boxes, cylinders, discs, rings).

| Folder | Contents |
|---|---|
| `src/core/` | Pure logic with **no OpenGL**, unit tested: vectors, laser tracing (ray stack with beam splitter), collision, level data, effects, question generator |
| `src/game/` | Camera, mirror aiming, and the game state machine (title, playing, solved, door, cases, terminal question, ending) |
| `src/gfx/` | OpenGL drawing: view, primitives, lighting, props, laser beam rendering, debug drawing |
| `src/ui/` | Heads-up display and screens (title, pause, help, ending, status panels) |
| `src/audio/` | Sound with miniaudio |
| `tests/` | Eight test programs run by `ctest` |
| `tools/` | Python scripts that generate and check the sound effects |
| `assets/sounds/` | The generated WAV files |
| `docs/` | Progress log, implementation report, viva and report notes |

Main ideas: the laser is traced as a stack of rays; each hit is found with ray-box and ray-mirror tests; a mirror reflects with `r = d - 2(d.n)n`; a beam splitter pushes a reflected and a transmitted ray at half intensity; levels are plain data, so the same solver and tests work for both levels.

## Documents

- `docs/IMPLEMENTATION_REPORT.md` - detailed description of everything built, step by step
- `docs/PROGRESS.md` - decisions, known issues and finished steps
- `docs/VIVA_NOTES.md` - notes for explaining each module
- `docs/REPORT_NOTES.md` - material and screenshot list for the report
- `PLAN.md`, `LEVEL2_PLAN.md` - the original plans
- `CREDITS.md` - third-party libraries and licences

## Credits

GLFW (zlib/libpng), miniaudio (public domain / MIT-0), stb_easy_font (MIT / public domain). All code, geometry and sounds are written for this project. See `CREDITS.md`.
