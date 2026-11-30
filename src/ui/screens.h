// screens.h - the full-screen overlays and the physics readout (all use the HUD helpers).
// Call these between hudBegin() and hudEnd().
#pragma once
#include "core/question.h"
#include "core/explanation.h"

// Text size that suits the window: about 1 for a small window, up to 2 for a big one.
float uiScale(int width, int height);

// Title screen: name, "optics trainer", story, how to play, and two level buttons.
// hover = the button under the mouse (0 = Level 1, 1 = Level 2) or -1.
void drawTitleScreen(int width, int height, int hover);

// Which level button (0 = Level 1, 1 = Level 2) is at pixel (x, y) of the last drawn title screen, or -1.
int titleButtonAt(int width, int height, float x, float y);

// "PAUSED" with the keys that matter while paused.
void drawPauseScreen(int width, int height);

// Ending: "Power restored. You escaped!" plus the real-world uses of the reflection law.
void drawEndingScreen(int width, int height);

// Help overlay (H): goal, controls and the law of reflection explained.
// Short controls block and one-line physics facts; the Level 2 lines are shown only when `level2` is true.
void drawHelpOverlay(int width, int height, bool level2);

// Physics readout shown while a mirror is under the crosshair (application layer, CO4).
// beamHitsMirror: the laser is reflecting off the front of that mirror right now.
// incidenceDeg / reflectionDeg: the measured angles (only used if beamHitsMirror).
void drawPhysicsReadout(int width, int height, bool beamHitsMirror, float incidenceDeg, float reflectionDeg);

// Terminal question overlay (Level 2). options are shown as 1, 2, 3; `wrong` shows the hint after a wrong answer.
void drawQuestionOverlay(int width, int height, const TerminalQuestion& question, bool wrong);

// The window shown after a solve: the player's own mirror settings and the physics behind them.
// Closed with Enter or a right click.
void drawExplanationOverlay(int width, int height, const Explanation& explanation);

// The real-world line shown for a few seconds after a correct answer (a small panel near the bottom).
void drawFactBanner(int width, int height, const char* text);

// Level 2 status in the top-left corner: case n of N, the state of Node A and Node B, and a bar that
// fills while both nodes are lit (hold = 0..1: the 0.5 s they must stay lit).
void drawLevel2Status(int width, int height, int caseNumber, int caseTotal, bool nodeA, bool nodeB, float hold);
