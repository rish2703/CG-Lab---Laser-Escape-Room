// laser.h - laser beam tracing (pure function, no OpenGL, unit tested).
#pragma once
#include "types.h"
#include <vector>

// The trace never creates more than this many segments, so a setup that keeps splitting the
// beam (for example two facing splitters) cannot run away.
constexpr int MAX_BEAM_SEGMENTS = 32;

// Traces the beam from the emitter through mirror reflections and beam splitters, in the XZ plane
// at the emitter's height. Every beam piece ("ray") stops at a wall, an obstacle, the back of a
// mirror, a sensor, or when it has bounced more than maxBounces times.
//   - Mirror: reflects only on its front face. Splitter: from either side it makes TWO rays,
//     the reflected one and the transmitted one, each with half the intensity.
// Resets every sensor's hit flag, then sets it to true for each sensor a ray reaches.
// Returns the beam as a list of straight segments (for drawing), each with its intensity.
// If `hits` is not null, one MirrorHit is appended per reflection or split.
std::vector<LaserSegment> traceLaser(const Emitter& emitter,
                                     const std::vector<Mirror>& mirrors,
                                     const std::vector<Box>& obstacles,
                                     const Room& room,
                                     std::vector<Sensor>& sensors,
                                     int maxBounces = 8,
                                     std::vector<MirrorHit>* hits = nullptr);

// Convenience version for a level with a single sensor (Level 1 and most unit tests).
std::vector<LaserSegment> traceLaser(const Emitter& emitter,
                                     const std::vector<Mirror>& mirrors,
                                     const std::vector<Box>& obstacles,
                                     const Room& room,
                                     Sensor& sensor,
                                     int maxBounces = 8,
                                     std::vector<MirrorHit>* hits = nullptr);
