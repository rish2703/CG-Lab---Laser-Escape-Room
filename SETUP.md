# Setup: running Laser Escape Room on another laptop

Follow these steps on a Windows 10 or 11 laptop. The first build needs internet, because CMake downloads GLFW. It takes a few minutes.

## 1. Install the tools (once)

| Tool | What to install | How to check |
|---|---|---|
| **Visual Studio Build Tools** (or Visual Studio) | During setup tick **"Desktop development with C++"** | Open "Developer PowerShell for VS" from the Start menu |
| **CMake 3.20 or newer** | https://cmake.org/download (tick "Add CMake to the PATH") | `cmake --version` |
| **Git** | https://git-scm.com/download/win | `git --version` |

Python is **not needed** to run the game. The sound files are already in the repo.

After installing, close and reopen the terminal so the new PATH is picked up.

## 2. Get the code

```powershell
git clone https://github.com/rish2703/CG-Lab---Laser-Escape-Room.git
cd CG-Lab---Laser-Escape-Room
```

## 3. Build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

The first command downloads GLFW and sets up the build. The second compiles the game and the tests. When it finishes, the game is at `build\Release\laser_escape.exe`.

## 4. Run the game

```powershell
.\build\Release\laser_escape.exe
```

Run it from the project folder. Pick **LEVEL 1** or **LEVEL 2** on the title screen (click, or press 1 or 2). Press **H** in the game for the controls, **F11** for full screen and **F3** to see the frame rate.

If you move `laser_escape.exe` somewhere else, copy the folder `build\Release\assets` next to it, otherwise the game runs without sound.

## 5. Run the tests (optional)

```powershell
ctest --test-dir build -C Release --output-on-failure
```

All 8 test programs should pass.

## Quick controls

W A S D walk, mouse look, Q / E turn a mirror, Z / C slide a mirror (Level 2), T use the terminal (Level 2), 1 / 2 / 3 answer a question, Enter or right click closes the explanation window, F flashlight, R restart, P pause, H help, Esc free the mouse.

## If something goes wrong

| Problem | Fix |
|---|---|
| `cmake` is not recognised | Reopen the terminal, or reinstall CMake with "Add to PATH". |
| CMake cannot find a C++ compiler | Install "Desktop development with C++" in Visual Studio Build Tools, then try again in "Developer PowerShell for VS". |
| Download of GLFW fails | Check the internet connection (and that `git --version` works), then delete the `build` folder and run step 3 again. |
| The window opens but is black, or the game closes at once | Update the graphics driver. On a laptop with two GPUs, open Windows Settings, System, Display, Graphics, add `laser_escape.exe` and choose the **power saving (integrated)** GPU. On our development laptop the Intel GPU works and the NVIDIA GPU does not. |
| No sound | Check that a speaker is the default output device. The game still runs without sound. |
| The mouse is stuck in the window | Press **Esc** once to free it. Press Esc again to quit. |
| Antivirus blocks the exe | Allow it, or run it from a folder you have excluded. It is our own unsigned build. |
| Old build files cause errors | Delete the `build` folder and repeat step 3. |

The window title and the console show the graphics card in use (`GL_RENDERER`). The game needs OpenGL 1.1 or newer, which every Windows graphics driver provides.
