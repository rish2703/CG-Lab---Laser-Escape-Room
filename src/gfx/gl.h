// gl.h - include the system OpenGL header the right way on every OS.
// On Windows, <windows.h> must come first (GL/gl.h needs its macros).
// Only OpenGL 1.1 functions exist in the Windows header - use nothing newer.
#pragma once
#ifdef _WIN32
#include <windows.h>
#endif
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif
