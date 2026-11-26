// effects.h - small visual effects computed as pure functions of time (no OpenGL, unit tested).
// Nothing here stores state, so there is no particle system to manage: the same
// inputs always give the same result, and a paused game (frozen time) freezes them too.
#pragma once
#include "vec.h"

// ---------------------------------------------------------------- start-up flicker
// The emergency power is unstable when a level starts: the flashlight stutters for a
// short time, then holds steady.
constexpr float FLICKER_DURATION = 1.4f;       // seconds

// Flashlight brightness multiplier, 0..1, for t seconds after the level started.
// 1 = normal. Dips become rarer as time goes on and the last 0.25 s blend back to 1.
float flickerPower(float t);

// ---------------------------------------------------------------- sparks
// A handful of small glowing dots that fly off a mirror hit point.
constexpr int SPARKS_PER_HIT = 8;

struct Spark {
    Vec3  pos;       // where the spark is now
    float radius;    // size of its glow (metres)
    float alpha;     // brightness 0..1 (fades out as the spark ages)
};

// Spark number `k` of the hit with number `seed`, at time `time` (seconds).
// origin = hit point, normal = unit direction pointing away from the surface (sparks fly that way).
// Each spark lives about 0.6 s and then restarts, so a steady stream of sparks appears.
Spark sparkAt(Vec3 origin, Vec3 normal, int seed, int k, float time);

// Pseudo-random number in [0, 1) from an integer (a small integer hash).
float hash01(unsigned int n);
