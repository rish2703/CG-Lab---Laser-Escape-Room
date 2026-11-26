// collision.h - 2D ray intersection helpers (no OpenGL).
// All functions work in the XZ plane (Vec2.y = world Z).
// A ray is P + t*d with t > 0.
#pragma once
#include "vec.h"

// Ray against the line segment A..B. On a hit, t is the distance along the ray
// (in units of |d|). Returns false if parallel or the segment is missed.
bool raySegment(Vec2 P, Vec2 d, Vec2 A, Vec2 B, float& t);

// Ray against an axis-aligned 2D box (slab method). Gives the distances where
// the ray enters and leaves the box. tEnter is negative if P is inside.
bool raySlab2D(Vec2 P, Vec2 d, Vec2 bmin, Vec2 bmax, float& tEnter, float& tExit);

// Ray against a circle (d must be unit length). t = first hit in front of P.
bool rayCircle(Vec2 P, Vec2 d, Vec2 C, float r, float& t);
