# Progress

**Current step:** 1 - Skeleton and smoke test (waiting for the student to confirm the window)
**Next step:** 2 - Laser tracing and tests

## Machine

- Windows 11, NVIDIA GeForce GTX 1650 + Intel UHD (laptop, two GPUs)
- Visual Studio 2026 Build Tools (MSVC 19.51), CMake 4.3.3, Git 2.49, Python 3.11.9
- Project lives in `C:\Users\rishi\dev\laser-escape-room` (moved out of OneDrive so builds are not synced/locked)

## Decisions

- VS 2026 Build Tools are used instead of the 2022 version named in the plan (already installed, works the same).
- Dual-GPU laptop: the game runs on the **Intel UHD GPU** (OpenGL 4.6). The student says the NVIDIA GPU does not work on this machine, so we do not request it (no `NvOptimusEnablement` export).
- Git push is postponed to the end of the project; the GitHub account for it is `rish2703`.

## Known issues

- None yet.

## Finished steps

- Step 0: environment doctor - all tools present, nothing installed; MSVC + CMake + OpenGL test build ran.
