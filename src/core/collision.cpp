// collision.cpp - 2D ray intersection helpers. See collision.h.
#include "collision.h"
#include <algorithm>
#include <limits>

// Small distance used to ignore hits at (almost) the ray start, so a beam
// leaving a surface does not immediately hit that same surface again.
static const float EPS_T = 1e-4f;

// Ray P + t*d  vs  segment A + u*e  (e = B - A, u in [0,1]).
// Set them equal and rearrange:   t d - u e = A - P   (call A - P "AP").
// Cross both sides with e (cross(e,e) = 0):  t cross(d,e)  = cross(AP,e)  ->  t = cross(AP,e) / cross(d,e)
// Cross both sides with d (cross(d,d) = 0): -u cross(e,d)  = cross(AP,d)  ->  u = cross(AP,d) / cross(d,e)
// (using cross(e,d) = -cross(d,e)). If cross(d,e) = 0 the ray and segment are parallel.
bool raySegment(Vec2 P, Vec2 d, Vec2 A, Vec2 B, float& t) {
    Vec2 e = B - A;
    float denom = cross2(d, e);
    if (std::fabs(denom) < 1e-6f) return false;     // ray parallel to the segment
    Vec2 AP = A - P;
    t       = cross2(AP, e) / denom;
    float u = cross2(AP, d) / denom;
    return t > EPS_T && u >= 0.0f && u <= 1.0f;    // in front of us, and between A and B
}

// Slab method: a box is the overlap of two "slabs" (x between lo and hi, and
// z between lo and hi). For each slab find the t where the ray enters and
// leaves it; the ray is inside the box between the LATEST entry and the
// EARLIEST exit. If latest entry > earliest exit, the ray misses.
bool raySlab2D(Vec2 P, Vec2 d, Vec2 bmin, Vec2 bmax, float& tEnter, float& tExit) {
    float t0 = -std::numeric_limits<float>::infinity();
    float t1 =  std::numeric_limits<float>::infinity();
    for (int axis = 0; axis < 2; ++axis) {
        float p  = (axis == 0) ? P.x    : P.y;
        float dd = (axis == 0) ? d.x    : d.y;
        float lo = (axis == 0) ? bmin.x : bmin.y;
        float hi = (axis == 0) ? bmax.x : bmax.y;
        if (std::fabs(dd) < 1e-8f) {
            // Ray parallel to this slab: it is either always inside it or never.
            if (p < lo || p > hi) return false;
        } else {
            float ta = (lo - p) / dd;
            float tb = (hi - p) / dd;
            if (ta > tb) std::swap(ta, tb);
            t0 = std::max(t0, ta);
            t1 = std::min(t1, tb);
            if (t0 > t1) return false;
        }
    }
    tEnter = t0;
    tExit  = t1;
    return true;
}

// Same slab idea as raySlab2D, with three slabs (x, y, z).
bool rayBox3D(Vec3 o, Vec3 d, Vec3 bmin, Vec3 bmax, float& tEnter, float& tExit) {
    const float p[3]  = { o.x, o.y, o.z };
    const float dd[3] = { d.x, d.y, d.z };
    const float lo[3] = { bmin.x, bmin.y, bmin.z };
    const float hi[3] = { bmax.x, bmax.y, bmax.z };
    float t0 = -std::numeric_limits<float>::infinity();
    float t1 =  std::numeric_limits<float>::infinity();
    for (int a = 0; a < 3; ++a) {
        if (std::fabs(dd[a]) < 1e-8f) {
            if (p[a] < lo[a] || p[a] > hi[a]) return false;   // parallel to this slab and outside it
        } else {
            float ta = (lo[a] - p[a]) / dd[a];
            float tb = (hi[a] - p[a]) / dd[a];
            if (ta > tb) std::swap(ta, tb);
            t0 = std::max(t0, ta);
            t1 = std::min(t1, tb);
            if (t0 > t1) return false;
        }
    }
    tEnter = t0;
    tExit  = t1;
    return true;
}

// Mirror local axes (PLAN.md section 8): local x = tangent (cos th, 0, -sin th),
// local z = normal (sin th, 0, cos th), local y = world y. Taking dot products
// with these axes converts a world vector into the mirror's frame.
bool rayMirror(Vec3 eye, Vec3 dir, const Mirror& m, float& tHit) {
    float th = radians(m.yawDeg);
    Vec3 tx = {  std::cos(th), 0.0f, -std::sin(th) };
    Vec3 nz = {  std::sin(th), 0.0f,  std::cos(th) };

    Vec3 o  = eye - m.pos;                                   // origin relative to the mirror centre
    Vec3 lo = { dot(o, tx),   o.y,   dot(o, nz) };           // ray origin in the mirror's frame
    Vec3 ld = { dot(dir, tx), dir.y, dot(dir, nz) };         // ray direction in the mirror's frame

    Vec3 half = { m.width * 0.5f, m.height * 0.5f, 0.15f };  // 0.15 = half thickness (generous, easier to aim)
    float tIn, tOut;
    if (!rayBox3D(lo, ld, half * -1.0f, half, tIn, tOut)) return false;
    if (tOut < 0.0f) return false;                           // the box is behind us
    tHit = tIn > 0.0f ? tIn : 0.0f;
    return true;
}

// Circle vs box. The point of the box closest to the circle centre is the
// centre clamped into the box. If that point is closer than r, they overlap;
// the circle is pushed away from it along the line joining them (the contact normal).
bool resolveCircleBox(Vec2& c, float r, Vec2 bmin, Vec2 bmax) {
    Vec2 q = { clampf(c.x, bmin.x, bmax.x), clampf(c.y, bmin.y, bmax.y) };   // closest point on the box
    Vec2 diff = c - q;
    float d2 = dot(diff, diff);
    if (d2 >= r * r) return false;                  // not touching

    if (d2 > 1e-8f) {
        c = q + diff * (r / std::sqrt(d2));         // centre outside the box: push out along the normal
    } else {
        // Centre is INSIDE the box (should be rare). Leave through the nearest face:
        // the axis with the smallest penetration, plus the radius.
        float left  = c.x - bmin.x, right = bmax.x - c.x;
        float down  = c.y - bmin.y, up    = bmax.y - c.y;
        float m = std::min(std::min(left, right), std::min(down, up));
        if      (m == left)  c.x = bmin.x - r;
        else if (m == right) c.x = bmax.x + r;
        else if (m == down)  c.y = bmin.y - r;
        else                 c.y = bmax.y + r;
    }
    return true;
}

bool circleOverlapsBox(Vec2 c, float r, Vec2 bmin, Vec2 bmax) {
    // Same idea as resolveCircleBox: the closest point of the box to the centre is the centre clamped into the box.
    Vec2 q = { clampf(c.x, bmin.x, bmax.x), clampf(c.y, bmin.y, bmax.y) };
    Vec2 diff = c - q;
    return dot(diff, diff) < r * r;
}

bool boxesOverlap2D(Vec2 amin, Vec2 amax, Vec2 bmin, Vec2 bmax) {
    // Two boxes overlap when they overlap on BOTH axes. The tiny tolerance makes boxes that only
    // touch (up to float rounding error) count as NOT overlapping.
    const float eps = 1e-4f;
    return amin.x < bmax.x - eps && amax.x > bmin.x + eps && amin.y < bmax.y - eps && amax.y > bmin.y + eps;
}

void resolvePlayer(Vec2& c, float r, const std::vector<Box>& blockers, const Box& roomBounds) {
    for (int pass = 0; pass < 3; ++pass) {
        bool any = false;
        for (const Box& b : blockers)
            any |= resolveCircleBox(c, r, toXZ(b.min), toXZ(b.max));
        // Stay inside the room: the centre must be at least r away from every wall.
        c.x = clampf(c.x, roomBounds.min.x + r, roomBounds.max.x - r);
        c.y = clampf(c.y, roomBounds.min.z + r, roomBounds.max.z - r);
        if (!any) break;                            // nothing was pushed: done
    }
}

// Circle: |P + t d - C|^2 = r^2. With m = P - C and |d| = 1 this becomes
// t^2 + 2 (m.d) t + (m.m - r^2) = 0, i.e. t = -b +- sqrt(b^2 - c).
bool rayCircle(Vec2 P, Vec2 d, Vec2 C, float r, float& t) {
    Vec2 m = P - C;
    float b = dot(m, d);
    float c = dot(m, m) - r * r;
    float disc = b * b - c;
    if (disc < 0.0f) return false;                  // the line misses the circle
    float s = std::sqrt(disc);
    t = -b - s;                                     // nearer intersection
    if (t < EPS_T) t = -b + s;                      // we start inside: use the far one
    return t > EPS_T;
}
