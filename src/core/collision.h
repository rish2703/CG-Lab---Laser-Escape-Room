// collision.h - 2D ray intersection helpers (no OpenGL).
// All functions work in the XZ plane (Vec2.y = world Z).
// A ray is P + t*d with t > 0.
#pragma once
#include "vec.h"
#include "types.h"
#include <vector>

// Ray against the line segment A..B. On a hit, t is the distance along the ray
// (in units of |d|). Returns false if parallel or the segment is missed.
bool raySegment(Vec2 P, Vec2 d, Vec2 A, Vec2 B, float& t);

// Ray against an axis-aligned 2D box (slab method). Gives the distances where
// the ray enters and leaves the box. tEnter is negative if P is inside.
bool raySlab2D(Vec2 P, Vec2 d, Vec2 bmin, Vec2 bmax, float& tEnter, float& tExit);

// Ray against a circle (d must be unit length). t = first hit in front of P.
bool rayCircle(Vec2 P, Vec2 d, Vec2 C, float r, float& t);

// ---------------------------------------------------------------- 3D picking (aiming at mirrors)

// Ray against an axis-aligned 3D box (slab method on x, y and z). o = ray
// origin, d = direction (need not be unit). tEnter may be negative if o is inside.
bool rayBox3D(Vec3 o, Vec3 d, Vec3 bmin, Vec3 bmax, float& tEnter, float& tExit);

// Ray against a mirror. The mirror is a turned panel, so we do not test it in
// world space: we move the ray into the MIRROR'S OWN frame, where the mirror
// is an ordinary axis-aligned box (1.2 wide, 1.6 tall, 0.3 thick so it is easy
// to aim at), and run the slab test there. tHit = distance along the ray (in
// units of |dir|); use a unit dir to get metres.
bool rayMirror(Vec3 eye, Vec3 dir, const Mirror& m, float& tHit);

// ---------------------------------------------------------------- player collision
// Pushes a circle (centre c, radius r) out of an axis-aligned box.
// Returns true if they overlapped. Pushing along the contact normal means the
// player slides along walls instead of sticking to them.
bool resolveCircleBox(Vec2& c, float r, Vec2 bmin, Vec2 bmax);

// True if a circle (centre c, radius r) overlaps an axis-aligned 2D box (touching does not count).
bool circleOverlapsBox(Vec2 c, float r, Vec2 bmin, Vec2 bmax);

// True if two axis-aligned 2D boxes overlap (touching edges do not count).
bool boxesOverlap2D(Vec2 amin, Vec2 amax, Vec2 bmin, Vec2 bmax);

// Moves the player circle out of every blocking box, then keeps it inside the room.
// A few passes, because pushing out of one box can push into another (corners).
void resolvePlayer(Vec2& c, float r, const std::vector<Box>& blockers, const Box& roomBounds);
