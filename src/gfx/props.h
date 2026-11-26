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

// Mirror with frame, glass and stand, turned by yawDeg about the Y axis. A mirror on a rail also gets
// a small carriage; a beam splitter gets a teal frame and no solid glass.
// Local +Z is the reflective front face (PLAN.md section 8). targeted = the
// crosshair is on it (Step 9): the frame is drawn in a highlight colour.
void drawMirror(const Mirror& mirror, bool targeted);

// The translucent pane of a beam splitter. Call AFTER all opaque drawing (it uses blending and does not
// write depth); the frame and stand are drawn by drawMirror.
void drawSplitterGlass(const Mirror& splitter);

// The rails of all mirrors that can slide: a dark bar on the floor with end stops and a tick per step.
void drawRails(const std::vector<Mirror>& mirrors);

// Laser emitter box on the wall with a glowing red lens (pulses with time).
void drawEmitter(const Emitter& emitter, float time);

// Freestanding turret (Level 2): fixed pedestal and a head turned to aimYawDeg (beam direction
// (cos a, 0, sin a)), with a glowing lens at the end of its barrel.
// laserOn = false: the lens is dark (the laser is off until the terminal question is answered).
void drawTurret(const Emitter& emitter, float aimYawDeg, bool laserOn, float time);

// Sensor on a wall (any of the four): dark plate, glowing ring. Dim green until hit, then bright.
void drawSensor(const Sensor& sensor, bool lit, float time);

// The Level 2 terminal(s) of the level: a console whose screen pulses amber while it waits for the
// question (faster when the player is within reach) and is steady green once the laser is powered.
void drawTerminals(const Level& level, bool powered, bool playerNearby, float time);

// Lab dressing: desk with monitor, crates, control panel with warning beacon,
// wall pipes, ceiling fan, exit markers. `solved` turns the beacon and panel
// lights green. `time` (seconds) drives the spinning fan and beacon.
// ledMode (network lab only): 0 = the rack LEDs blink in their own rhythm, 1 = they all flash green
// together (a case was just cleared), 2 = they all stay green (the level is solved).
void drawLabProps(const Level& level, bool solved, float time, int ledMode = 0);
