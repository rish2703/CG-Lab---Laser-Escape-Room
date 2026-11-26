// laser_render.h - drawing the laser beam (PLAN.md section 9.5).
#pragma once
#include "core/types.h"
#include <vector>

// Draws the beam produced by traceLaser. Call it AFTER all opaque geometry:
// it uses additive blending and does not write to the depth buffer.
//   segments  : the beam polyline from traceLaser
//   hits      : mirror hits from traceLaser (a glow is drawn at each)
//   sensorHit : the beam reached the sensor (bigger green-white glow at the end)
//   sensorPos : sensor centre; when it is hit, the drawn beam runs on to it
//               (the trace itself stops at the sensor's hit circle, 0.4 m earlier)
//   eye       : camera position (the beam quads turn to face it)
//   time      : seconds, makes the beam pulse a little
void drawLaser(const Emitter& emitter,
               const std::vector<LaserSegment>& segments,
               const std::vector<MirrorHit>& hits,
               bool sensorHit, Vec3 sensorPos, Vec3 eye, float time);
