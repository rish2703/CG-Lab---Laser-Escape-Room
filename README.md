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
| F | Toggle flashlight |
| R | Reset the mirrors |
| F3 / F4 | Debug overlay / debug drawing |
| Esc | Release the mouse; press again to quit |

*(Pause, help overlay, the door, sound and the title and ending screens come in Phase 2; see `docs/PROGRESS.md`. L fades the room light and is a temporary test key.)*

## Project layout

See `PLAN.md` section 7. Third-party code and licences are listed in `CREDITS.md`.
