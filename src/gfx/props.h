// props.h - drawing the things in the room (opaque, lit geometry).
// Everything is built from the primitives in draw.h. Colours are set here
// with glColor (GL_COLOR_MATERIAL must be enabled). More props arrive in Step 7.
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

// Simple stand-in for a mirror: a glass panel on a stand, turned by yawDeg.
// (Replaced by the proper mirror model with frame in Step 7.)
void drawMirrorPlaceholder(const Mirror& mirror);
