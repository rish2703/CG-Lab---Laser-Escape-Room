// view.h - our own replacements for gluPerspective and gluLookAt.
// (No GLU: writing them ourselves shows the viewing pipeline, Unit IV.)
#pragma once
#include "core/vec.h"

// Multiplies the CURRENT matrix (call with GL_PROJECTION selected) by a
// perspective projection. fovY = vertical field of view in degrees.
void applyPerspective(float fovYDeg, float aspect, float zNear, float zFar);

// Multiplies the CURRENT matrix (call with GL_MODELVIEW selected) by the
// view matrix of a camera at `eye` looking at `center`, with `up` roughly up.
void applyLookAt(Vec3 eye, Vec3 center, Vec3 up);
