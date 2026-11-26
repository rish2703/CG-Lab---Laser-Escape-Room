# Credits

All game code, geometry and sounds are written for this project. The following
third-party libraries are used:

| Library | Version | Used for | Licence | Source |
|---|---|---|---|---|
| GLFW | 3.4 | Window, input, OpenGL context | zlib/libpng | https://github.com/glfw/glfw (downloaded by CMake at build time) |
| miniaudio (`third_party/miniaudio.h`) | 0.11.26 | Sound playback | Public domain (Unlicense) **or** MIT No Attribution, at our choice | https://github.com/mackron/miniaudio |
| stb_easy_font (`third_party/stb_easy_font.h`) | 1.2 | On-screen text | MIT **or** public domain (Unlicense), at our choice | https://github.com/nothings/stb |

OpenGL itself is provided by the graphics driver and the operating system.

## Ideas and techniques

- Optimus/PowerXpress exported symbols (`NvOptimusEnablement`, `AmdPowerXpressRequestHighPerformance`) in `src/main.cpp` ask laptops with two GPUs to use the dedicated one. This is a documented NVIDIA/AMD driver convention.
