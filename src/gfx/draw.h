// draw.h - basic shapes built from glBegin/glEnd, all with normals so that
// lighting works. Colour: call glColor3f before drawing (GL_COLOR_MATERIAL).
#pragma once
#include "core/vec.h"

// A flat rectangle split into nu x nv small quads (a grid).
// Corners: origin, origin+u, origin+u+v, origin+v. Every vertex gets `normal`.
// Big surfaces MUST be subdivided: fixed-function lighting is computed only
// at vertices, so a 2-triangle wall would show no flashlight spot at all.
void drawGridQuad(Vec3 origin, Vec3 u, Vec3 v, int nu, int nv, Vec3 normal);

// Solid axis-aligned box from min to max, normals pointing outwards.
void drawBox(Vec3 min, Vec3 max);

// Box of the given size centred on the origin (use with glTranslatef/glRotatef).
void drawBoxCentered(Vec3 size);

// Cylinder standing on y = 0 up to y = height, around the Y axis.
// `caps` = also draw the bottom and top discs.
void drawCylinder(float radius, float height, int slices, bool caps = true);

// Flat disc in the XZ plane at y = 0, facing +Y (rotate it to face elsewhere).
void drawDisc(float radius, int slices);

// Flat ring (disc with a hole) in the XZ plane at y = 0, facing +Y.
void drawRing(float innerRadius, float outerRadius, int slices);

// Upper half of a sphere (a dome) standing on y = 0, normals pointing outwards.
void drawDome(float radius, int slices, int stacks);
