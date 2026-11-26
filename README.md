# Laser Escape Room

An immersive first-person 3D puzzle game in OpenGL (fixed-function pipeline).
CS373IA Computer Graphics and Virtual Reality - Lab mini project.

> *The lab's power has failed. Redirect the emergency laser to the sensor to restore power and unlock the exit.*

## Requirements

- C++17 compiler (Windows: Visual Studio Build Tools with "Desktop development with C++")
- CMake 3.20 or newer
- Git (CMake uses it to download GLFW)
- Python 3 (only to regenerate the sound files: `python tools/gen_sounds.py`; the generated WAVs are already in `assets/sounds/`)

## Build and run (Windows, PowerShell)

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\laser_escape.exe
```

Run the tests (from Step 2 onwards):

```powershell
ctest --test-dir build -C Release --output-on-failure
```

## Controls

| Input | Action |
|---|---|
| Mouse | Look around |
| W A S D | Move |
| Q / E | Rotate the mirror under the crosshair by 5° (hold to repeat) |
| Left click | Capture the mouse again after Esc |
| Z / C | Slide the mirror under the crosshair along its rail (Level 2) |
| F | Toggle flashlight |
| R | Restart the level |
| P | Pause |
| H | Help (controls and the law of reflection) |
| 1 / 2, click | Title screen: choose Level 1 or Level 2 (Enter = Level 1) |
| T | Use the terminal (Level 2) |
| 1 / 2 / 3 | Answer the terminal question (Level 2) |
| Enter | After the ending: back to the title screen |
| F3 / F4 | Debug overlay / debug drawing |
| F11 | Full screen on / off |
| Esc | Release the mouse; press again to quit |

Current progress is tracked in `docs/PROGRESS.md`.

## Project layout

See `PLAN.md` section 7. Third-party code and licences are listed in `CREDITS.md`.

## Level 2 (Recalibration)

Level 2 is a network lab. A beam splitter divides the laser into two beams; each beam must reach its own node. Use T at the terminal to answer a reflection question, then slide (Z / C) and turn (Q / E) the two rail mirrors until both nodes stay lit for half a second. There are three cases; R resets only the current case.
