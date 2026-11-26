// screens.h - the full-screen overlays and the physics readout (all use the HUD helpers).
// Call these between hudBegin() and hudEnd().
#pragma once

// Text size that suits the window: about 1 for a small window, up to 2 for a big one.
float uiScale(int width, int height);

// Title screen: name, "optics trainer", story, how to play, how to start.
void drawTitleScreen(int width, int height);

// "PAUSED" with the keys that matter while paused.
void drawPauseScreen(int width, int height);

// Ending: "Power restored. You escaped!" plus the real-world uses of the reflection law.
void drawEndingScreen(int width, int height);

// Help overlay (H): goal, controls and the law of reflection explained.
void drawHelpOverlay(int width, int height);

// Physics readout shown while a mirror is under the crosshair (application layer, CO4).
// beamHitsMirror: the laser is reflecting off the front of that mirror right now.
// incidenceDeg / reflectionDeg: the measured angles (only used if beamHitsMirror).
void drawPhysicsReadout(int width, int height, bool beamHitsMirror, float incidenceDeg, float reflectionDeg);
