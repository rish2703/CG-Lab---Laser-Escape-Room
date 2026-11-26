// hud.h - 2D text on top of the 3D scene (PLAN.md section 9.8).
// Draw the HUD LAST, after all 3D drawing:
//     hudBegin(width, height);
//     hudText(10, 10, "hello", 2.0f, 1, 1, 1);
//     hudEnd();
#pragma once

// Switches to a pixel-based 2D view: (0,0) is the top-left corner, y grows
// downward, and lighting/depth test are off. Pass the framebuffer size in pixels.
void hudBegin(int width, int height);

// Restores the 3D state saved by hudBegin.
void hudEnd();

// Crosshair in the middle of the screen. `targeted` = a mirror is under it (drawn green).
void hudCrosshair(int width, int height, bool targeted);

// Like hudText, but the line is centred horizontally on x.
void hudTextCentered(float x, float y, const char* text, float scale, float r, float g, float b);

// Width in pixels of one line of text at the given scale.
float hudTextWidth(const char* text, float scale);

// A dark semi-transparent rectangle with a thin light border (a panel behind text).
void hudPanel(float x, float y, float width, float height, float alpha);

// Small diagram of the law of reflection, centred at (cx, cy), `radius` pixels big:
// a mirror surface, the dashed normal, the incoming ray and the reflected ray, both
// drawn angleDeg away from the normal (that is the law: the two angles are equal).
void hudReflectionDiagram(float cx, float cy, float radius, float angleDeg, float textScale);

// A horizontal progress bar: a dark track with a coloured fill of `fraction` (0..1) of its width.
void hudBar(float x, float y, float width, float height, float fraction, float r, float g, float b);

// Darkens the whole screen with a black layer (alpha 0 = nothing, 1 = black).
void hudDim(int width, int height, float alpha);

// Word-wrapped text: lines are at most maxWidth pixels wide. If `centered`, x is
// the centre line, otherwise the left edge. Returns the y just below the last line.
float hudParagraph(float x, float y, float maxWidth, const char* text, float scale,
                   float r, float g, float b, bool centered);

// Draws one line of text with its top-left corner at (x, y) pixels.
// `scale` enlarges the small built-in font (2 is comfortable to read).
void hudText(float x, float y, const char* text, float scale, float r, float g, float b);
