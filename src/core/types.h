// types.h - the game objects as plain data (no OpenGL).
// Units are metres, Y is up, -Z is north, +X is east (PLAN.md section 8).
#pragma once
#include "vec.h"

// Mirror: reflects only on its front face. Splitter (half-silvered mirror, Level 2): works from
// BOTH sides and splits a beam into a reflected and a transmitted branch of half intensity each.
enum class MirrorKind { Mirror, Splitter };

// A mirror on a stand. It rotates about Y exactly like glRotatef(yawDeg, 0, 1, 0). With th = yaw:
//   tangent (along the surface)  t = ( cos th, 0, -sin th )
//   reflective-face normal       n = ( sin th, 0,  cos th )
// Only the front face (the side n points to) reflects (a splitter splits from either side).
// Level 1 mirrors only change yawDeg. Level 2 mirrors can also SLIDE along a rail: slideStep
// (0 .. slideSteps) picks the position on the straight line from railA to railB.
struct Mirror {
    Vec3  pos;            // centre of the glass (y = 1.2, the laser height); for a rail mirror: derived from slideStep
    float yawDeg = 0;
    float width  = 1.2f;
    float height = 1.6f;
    MirrorKind kind = MirrorKind::Mirror;

    Vec3  railA, railB;   // rail end points (only used when slideSteps > 0)
    int   slideSteps = 0; // number of steps from railA to railB (0 = the mirror cannot slide)
    int   slideStep  = 0;

    bool hasRail() const { return slideSteps > 0; }
};

// Moves a rail mirror to the given step (clamped to 0 .. slideSteps) and updates its position.
inline void setSlideStep(Mirror& m, int step) {
    if (!m.hasRail()) return;
    step = step < 0 ? 0 : (step > m.slideSteps ? m.slideSteps : step);
    m.slideStep = step;
    float f = (float)step / (float)m.slideSteps;                 // 0 at railA .. 1 at railB
    m.pos = m.railA + (m.railB - m.railA) * f;
}

// Axis-aligned box: pillars, alcove walls, door panel, ...
struct Box {
    Vec3 min, max;
};

// Lab furniture. It blocks the PLAYER (collision) but is placed away from the
// beam path, so it never needs to block the laser. gfx/props.cpp draws each kind
// inside its box.
// TurretBase = the pedestal of the Level 2 turret (solid for the player; the turret code draws it).
// Terminal = the Level 2 console where the reflection question is answered (solid for the player;
// drawn by drawTerminals, which needs to know whether the laser is powered).
// ServerRack, Workbench and OpticalTable dress the Level 2 network lab.
enum class PropKind { Desk, Crate, ControlPanel, TurretBase, Terminal, ServerRack, Workbench, OpticalTable };
struct Prop {
    PropKind kind;
    Box      box;
    bool     blocksLaser = false;   // tall furniture (racks, the workbench) also stops the beam
};

// The laser source. dir is horizontal and normalised. The beam starts `muzzle` metres in front
// of pos (just past the lens; a freestanding turret uses a larger offset).
struct Emitter {
    Vec3  pos;
    Vec3  dir;
    float muzzle = 0.05f;
};

// Beam direction for a turret aim angle: (cos a, 0, sin a). a = 0 points east (+X) and a positive
// angle turns towards +Z (south), as in LEVEL2_PLAN.md.
inline Vec3 beamDirFromYawDeg(float aDeg) { return { std::cos(radians(aDeg)), 0.0f, std::sin(radians(aDeg)) }; }

// The target. Treated as a circle of this radius in the XZ plane.
struct Sensor {
    Vec3  pos;
    float radius = 0.4f;
    bool  hit    = false;
};

// Sliding door. openAmount goes 0 (closed) .. 1 (fully open).
struct Door {
    Box   closedBox;
    float openAmount = 0.0f;
    bool  opening    = false;
};

// The inside of the room.
struct Room {
    Box bounds;
};

// One straight piece of the laser beam, from a to b. intensity: 1 for the full beam, 0.5 after one
// split, 0.25 after two, ... (the renderer makes weaker beams dimmer).
struct LaserSegment {
    Vec3  a, b;
    float intensity = 1.0f;
};

// Recorded by traceLaser every time the beam reflects off a mirror front (or splits at a splitter).
// Used by the physics readout (law of reflection) on the HUD.
struct MirrorHit {
    bool  splitter = false;   // true if the beam hit a beam splitter (it was split, not just reflected)
    int   mirror = -1;        // index into the mirrors vector
    Vec3  point;              // where the beam touched the mirror
    Vec3  incoming;           // unit beam direction before reflection
    Vec3  normal;             // unit mirror normal (front face)
    float incidenceDeg = 0;   // angle between the incoming beam and the normal: acos(-d.n)
    float reflectionDeg = 0;  // angle between the outgoing beam and the normal: acos(r.n)
};

// Keeps a mirror yaw in (-180, 180] so it never grows without limit.
inline float wrapYawDeg(float deg) {
    while (deg >   180.0f) deg -= 360.0f;
    while (deg <= -180.0f) deg += 360.0f;
    return deg;
}

// Mirror helpers that follow the convention above (yaw in degrees).
inline Vec2 mirrorNormalXZ(float yawDeg)  { float th = radians(yawDeg); return {  std::sin(th), std::cos(th) }; }
inline Vec2 mirrorTangentXZ(float yawDeg) { float th = radians(yawDeg); return {  std::cos(th), -std::sin(th) }; }
