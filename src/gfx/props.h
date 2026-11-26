// props.h - drawing the things in the room (opaque geometry, plus a few glowing parts).
// Everything is built from the primitives in draw.h. Colours are set here with
// glColor (GL_COLOR_MATERIAL must be enabled). Glowing parts switch lighting off
// while they are drawn and restore the state afterwards.
#pragma once
#include "core/levels.h"
#include <vector>

// Floor, ceiling and the 4 walls of the room. Surfaces are split into ~0.5 m
// cells so that per-vertex lighting (the flashlight) looks smooth.
void drawRoomShell(const Room& room);

// Pillar and alcove walls (the level's obstacle boxes).
void drawObstacles(const Level& level);

// The door panel. openAmount 0 = closed, 1 = fully slid up (animated in Step 11/12).
void drawDoor(const Door& door, float openAmount);

// Mirror with frame, glass and stand, turned by yawDeg about the Y axis.
// Local +Z is the reflective front face (PLAN.md section 8). targeted = the
// crosshair is on it (Step 9): the frame is drawn in a highlight colour.
void drawMirror(const Mirror& mirror, bool targeted);

// Laser emitter box on the wall with a glowing red lens (pulses with time).
void drawEmitter(const Emitter& emitter, float time);

// Sensor on the wall: dark plate, glowing ring. Dim green until hit, then bright.
void drawSensor(const Sensor& sensor, bool lit, float time);

// Lab dressing: desk with monitor, crates, control panel with warning beacon,
// wall pipes, ceiling fan, exit markers. `solved` turns the beacon and panel
// lights green. `time` (seconds) drives the spinning fan and beacon.
void drawLabProps(const Level& level, bool solved, float time);
