// vec.h - tiny 2D/3D vector maths used everywhere (no OpenGL).
//
// Conventions (PLAN.md section 8): Y is up. The laser lives in the flat XZ
// plane, so a 3D point (x, y, z) becomes the 2D point Vec2{x, z}.
// IMPORTANT: in Vec2 the second component is called "y" but it holds the
// WORLD Z coordinate.
#pragma once
#include <cmath>

constexpr float PI = 3.14159265358979f;

inline float radians(float deg) { return deg * PI / 180.0f; }
inline float degrees(float rad) { return rad * 180.0f / PI; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Smooth 0..1 easing curve: slow start, slow end (used for door and lights).
inline float smoothstep01(float t) { t = clampf(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

// ---------------------------------------------------------------- Vec2
struct Vec2 {
    float x = 0, y = 0;   // y = world Z (see note above)
};
inline Vec2  operator+(Vec2 a, Vec2 b)   { return { a.x + b.x, a.y + b.y }; }
inline Vec2  operator-(Vec2 a, Vec2 b)   { return { a.x - b.x, a.y - b.y }; }
inline Vec2  operator*(Vec2 a, float s)  { return { a.x * s, a.y * s }; }
inline float dot(Vec2 a, Vec2 b)         { return a.x * b.x + a.y * b.y; }
inline float length(Vec2 a)              { return std::sqrt(dot(a, a)); }
inline Vec2  normalize(Vec2 a)           { float l = length(a); return l > 0 ? a * (1.0f / l) : a; }
// 2D "cross product": the z-part of the 3D cross product. Its sign says
// whether b is to the left or right of a; it is 0 when a and b are parallel.
inline float cross2(Vec2 a, Vec2 b)      { return a.x * b.y - a.y * b.x; }

// ---------------------------------------------------------------- Vec3
struct Vec3 {
    float x = 0, y = 0, z = 0;
};
inline Vec3  operator+(Vec3 a, Vec3 b)   { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vec3  operator-(Vec3 a, Vec3 b)   { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vec3  operator*(Vec3 a, float s)  { return { a.x * s, a.y * s, a.z * s }; }
inline float dot(Vec3 a, Vec3 b)         { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3  cross(Vec3 a, Vec3 b) {
    return { a.y * b.z - a.z * b.y,
             a.z * b.x - a.x * b.z,
             a.x * b.y - a.y * b.x };
}
inline float length(Vec3 a)              { return std::sqrt(dot(a, a)); }
inline Vec3  normalize(Vec3 a)           { float l = length(a); return l > 0 ? a * (1.0f / l) : a; }

// ---------------------------------------------------------------- 2D <-> 3D
inline Vec2 toXZ(Vec3 p)                 { return { p.x, p.z }; }          // drop the height
inline Vec3 fromXZ(Vec2 p, float height) { return { p.x, height, p.y }; }  // put it back
