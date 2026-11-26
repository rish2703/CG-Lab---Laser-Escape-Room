// types.h - the game objects as plain data (no OpenGL).
// Units are metres, Y is up, -Z is north, +X is east (PLAN.md section 8).
#pragma once
#include "vec.h"

// A rotatable mirror on a fixed stand. Only yawDeg changes during play.
// It rotates about Y exactly like glRotatef(yawDeg, 0, 1, 0). With th = yaw:
//   tangent (along the surface)  t = ( cos th, 0, -sin th )
//   reflective-face normal       n = ( sin th, 0,  cos th )
// Only the front face (the side n points to) reflects.
struct Mirror {
    Vec3  pos;            // centre of the glass (y = 1.2, the laser height)
    float yawDeg = 0;
    float width  = 1.2f;
    float height = 1.6f;
};

// Axis-aligned box: pillars, alcove walls, door panel, ...
struct Box {
    Vec3 min, max;
};

// Lab furniture. It blocks the PLAYER (collision) but is placed away from the
// beam path, so it never needs to block the laser. gfx/props.cpp draws each kind
// inside its box.
enum class PropKind { Desk, Crate, ControlPanel };
struct Prop {
    PropKind kind;
    Box      box;
};

// The laser source. dir is horizontal and normalised.
struct Emitter {
    Vec3 pos;
    Vec3 dir;
};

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

// One straight piece of the laser beam, from a to b.
struct LaserSegment {
    Vec3 a, b;
};

// Recorded by traceLaser every time the beam reflects off a mirror front.
// Used by the physics readout (law of reflection) on the HUD.
struct MirrorHit {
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
