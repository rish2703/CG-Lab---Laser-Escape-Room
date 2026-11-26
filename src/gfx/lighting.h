// lighting.h - fixed-function lights: dim ambient, flashlight, room light.
// PLAN.md section 9.3. At most 2 lights are used:
//   GL_LIGHT0 = the player's flashlight (a spotlight at the eye)
//   GL_LIGHT1 = the room light on the ceiling (off until the level is solved)
#pragma once
#include "core/vec.h"

// Call ONCE after the OpenGL context exists: enables lighting, sets the very
// dim global ambient light and the fixed light settings (colours, cone, attenuation).
void lightingInit();

// Call EVERY FRAME right after applyLookAt (and not inside a glPushMatrix that
// moves things): OpenGL transforms a light's position/direction by the modelview
// matrix that is current at the moment glLightfv is called.
//   eye, forward      : camera position and view direction (the flashlight follows them)
//   flashlightOn      : F key toggles this
//   roomLight         : 0 = off .. 1 = fully on (see roomLightLevel)
//   flashlightPower   : 0..1 multiplier, used later for the start-up flicker (1 = normal)
void lightingUpdate(Vec3 eye, Vec3 forward, bool flashlightOn, float roomLight, float flashlightPower = 1.0f);

// Turns "how far through the fade are we" (0..1) into a smooth brightness (0..1),
// slow at both ends, so the room light does not just pop on.
inline float roomLightLevel(float fadeProgress) { return smoothstep01(fadeProgress); }
