// laser.h - laser beam tracing (pure function, no OpenGL, unit tested).
#pragma once
#include "types.h"
#include <vector>

// Traces the beam from the emitter through mirror reflections, in the XZ plane
// at the emitter's height. Stops at a wall, an obstacle, the back of a mirror,
// the sensor, or after maxBounces reflections.
// Resets sensor.hit, then sets it to true if the beam reaches the sensor.
// Returns the beam as a list of straight segments (for drawing).
// If `hits` is not null, one MirrorHit is appended per reflection (in beam order).
std::vector<LaserSegment> traceLaser(const Emitter& emitter,
                                     const std::vector<Mirror>& mirrors,
                                     const std::vector<Box>& obstacles,
                                     const Room& room,
                                     Sensor& sensor,
                                     int maxBounces = 8,
                                     std::vector<MirrorHit>* hits = nullptr);
