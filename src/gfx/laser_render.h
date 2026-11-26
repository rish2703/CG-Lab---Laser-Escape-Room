// laser_render.h - drawing the laser beam (PLAN.md section 9.5).
#pragma once
#include "core/types.h"
#include <vector>

// Draws the beam produced by traceLaser. Call it AFTER all opaque geometry:
// it uses additive blending and does not write to the depth buffer.
//   segments  : the beam polyline from traceLaser
//   hits      : mirror hits from traceLaser (a glow is drawn at each)
//   sensors   : the level's sensors with this frame's hit flags (the drawn beam runs on to a lit
//               sensor's face; the trace itself stops 0.4 m earlier, at the sensor's hit circle)
//   eye       : camera position (the beam quads turn to face it)
//   time      : seconds, makes the beam pulse a little
// A segment's intensity (weaker after a beam splitter) makes it dimmer.
void drawLaser(const Emitter& emitter,
               const std::vector<LaserSegment>& segments,
               const std::vector<MirrorHit>& hits,
               const std::vector<Sensor>& sensors, Vec3 eye, float time);
