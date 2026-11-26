// debug_draw.h - F4 debug drawing: shows what the maths sees.
#pragma once
#include "core/levels.h"
#include <vector>

// Draws on top of the scene (depth test off, no lighting):
//   cyan wireframes : every box the player collides with
//   yellow lines    : each mirror's normal (the side that reflects)
//   green lines     : the traced laser segments exactly as traceLaser returned them
//   red crosses     : every hit point (where the beam changes direction or ends)
void drawDebug(const Level& level,
               const std::vector<Mirror>& mirrors,
               const std::vector<LaserSegment>& segments,
               const std::vector<MirrorHit>& hits,
               float doorOpenAmount);
