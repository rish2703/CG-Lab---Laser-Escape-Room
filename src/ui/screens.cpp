// screens.cpp - title, pause, ending, help and the physics readout. See screens.h.
#include "ui/screens.h"
#include "ui/hud.h"
#include <algorithm>
#include <cstdio>

float uiScale(int width, int height) {
    float s = std::min(width / 700.0f, height / 420.0f);       // fits the text blocks below into the window
    return std::max(1.0f, std::min(2.0f, s));
}

// Height of one line of text at this scale (matches the line pitch used by hudParagraph).
static float lineH(float scale) { return 13.0f * scale; }

void drawTitleScreen(int w, int h) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    hudDim(w, h, 0.65f);

    float y = h * 0.07f;
    hudTextCentered(cx, y, "LASER ESCAPE ROOM", 3.0f * s, 1.0f, 0.35f, 0.3f);
    y += 34.0f * s;
    hudTextCentered(cx, y, "An interactive optics trainer", 1.2f * s, 0.8f, 0.9f, 1.0f);
    y += 28.0f * s;

    y = hudParagraph(cx, y, w * 0.62f,
        "The lab's power has failed. Redirect the emergency laser to the sensor to restore power "
        "and unlock the exit.", s, 0.92f, 0.92f, 0.92f, true);
    y += 16.0f * s;

    hudTextCentered(cx, y, "HOW TO PLAY", 1.1f * s, 1.0f, 0.9f, 0.4f);
    y += lineH(1.1f * s) + 4.0f * s;
    y = hudParagraph(cx, y, w * 0.7f,
        "1.  Find the red laser emitter on one wall and the green sensor on the opposite wall.",
        s, 0.85f, 0.85f, 0.85f, true);
    y = hudParagraph(cx, y, w * 0.7f,
        "2.  Aim the crosshair at a mirror and turn it with Q and E so the beam bounces around the pillar into the sensor.",
        s, 0.85f, 0.85f, 0.85f, true);
    y = hudParagraph(cx, y, w * 0.7f,
        "3.  When the sensor lights up the door opens: walk into the exit.",
        s, 0.85f, 0.85f, 0.85f, true);
    y += 20.0f * s;

    hudTextCentered(cx, y, "Click or press ENTER to start", 1.4f * s, 0.4f, 1.0f, 0.5f);
    y += 26.0f * s;
    hudTextCentered(cx, y, "Press H at any time for the controls and the law of reflection", 0.9f * s, 0.7f, 0.7f, 0.7f);
}

void drawPauseScreen(int w, int h) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    hudDim(w, h, 0.55f);
    hudTextCentered(cx, h * 0.36f, "PAUSED", 3.0f * s, 1.0f, 1.0f, 1.0f);
    hudTextCentered(cx, h * 0.36f + 40.0f * s, "P  resume      R  restart the level      H  help", s, 0.85f, 0.85f, 0.85f);
}

void drawEndingScreen(int w, int h) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    hudDim(w, h, 0.5f);

    float y = h * 0.16f;
    hudTextCentered(cx, y, "Power restored.", 3.0f * s, 0.4f, 1.0f, 0.5f);
    y += 34.0f * s;
    hudTextCentered(cx, y, "You escaped!", 3.0f * s, 0.4f, 1.0f, 0.5f);
    y += 44.0f * s;

    // The application layer (CO4): connect the game to the real world.
    y = hudParagraph(cx, y, w * 0.62f,
        "You sent the laser to the sensor using the law of reflection: the angle of incidence equals the angle of reflection.",
        s, 0.95f, 0.95f, 0.95f, true);
    y += 10.0f * s;
    y = hudParagraph(cx, y, w * 0.62f,
        "The same principle is used in periscopes, laser security alarms, solar mirror concentrators and optical communication.",
        s, 0.8f, 0.9f, 1.0f, true);
    y += 26.0f * s;
    hudTextCentered(cx, y, "Press ENTER to play again", 1.4f * s, 1.0f, 1.0f, 1.0f);
}

void drawHelpOverlay(int w, int h) {
    const float s = uiScale(w, h);
    const float cx = w * 0.5f;
    hudDim(w, h, 0.82f);

    float y = h * 0.05f;
    hudTextCentered(cx, y, "HOW TO PLAY", 2.4f * s, 1.0f, 0.9f, 0.4f);
    y += 28.0f * s;

    const float textW = w * 0.72f, left = cx - textW * 0.5f;
    y = hudParagraph(left, y, textW,
        "GOAL: send the laser from the red emitter to the green sensor on the opposite wall. "
        "The pillar blocks the straight path, so bounce the beam off the two mirrors. "
        "When the sensor lights up, the door opens: walk into the exit.",
        s, 0.92f, 0.92f, 0.92f, false);
    y += 10.0f * s;

    hudText(left, y, "CONTROLS", 1.1f * s, 0.6f, 0.85f, 1.0f);
    y += lineH(1.1f * s);
    const char* controls[] = {
        "W A S D            move",
        "Mouse              look around",
        "Q / E              turn the mirror under the crosshair by 5 degrees (hold to repeat)",
        "Z / C              slide a mirror along its rail (Level 2, hold to repeat)",
        "F                  flashlight on / off",
        "R                  restart the level",
        "P                  pause",
        "H                  show / hide this help",
        "F3 / F4            debug text / debug drawing",
        "Esc                free the mouse (press again to quit)",
    };
    for (const char* line : controls) {
        hudText(left, y, line, s, 0.85f, 0.85f, 0.85f);
        y += lineH(s);
    }
    y += 10.0f * s;

    hudText(left, y, "LAW OF REFLECTION", 1.1f * s, 0.6f, 0.85f, 1.0f);
    y += lineH(1.1f * s);
    y = hudParagraph(left, y, textW,
        "A mirror sends light back so that the angle of incidence equals the angle of reflection. "
        "Both angles are measured from the normal, the line that sticks straight out of the mirror. "
        "If you turn a mirror by 5 degrees, the reflected beam turns by 10 degrees. "
        "Only the shiny front side reflects: the back side absorbs the beam.",
        s, 0.92f, 0.92f, 0.92f, false);
    y += 14.0f * s;

    hudTextCentered(cx, y, "Press H or Esc to close", s, 0.6f, 0.6f, 0.6f);
}

void drawPhysicsReadout(int w, int h, bool beamHitsMirror, float incidenceDeg, float reflectionDeg) {
    const float s = uiScale(w, h);
    const float ts = 0.9f * s;                                  // text scale inside the panel

    char line1[64], line2[64];
    const char* title = "LAW OF REFLECTION";
    if (beamHitsMirror) {
        std::snprintf(line1, sizeof(line1), "Angle of incidence = %.0f deg", incidenceDeg);
        std::snprintf(line2, sizeof(line2), "Angle of reflection = %.0f deg", reflectionDeg);
    } else {
        std::snprintf(line1, sizeof(line1), "No laser on this mirror yet.");
        std::snprintf(line2, sizeof(line2), "Turn it so the beam hits its front.");
    }

    float panelW = std::max(hudTextWidth(line1, ts), std::max(hudTextWidth(line2, ts), hudTextWidth(title, ts))) + 24.0f * s;
    float diagramR = 40.0f * s;
    float panelH = lineH(ts) * 3.0f + (beamHitsMirror ? diagramR * 2.0f + 30.0f * s : 14.0f * s) + 16.0f * s;
    float x = w - panelW - 18.0f, y = h * 0.5f - panelH * 0.5f;

    hudPanel(x, y, panelW, panelH, 0.6f);
    float ty = y + 8.0f * s;
    hudTextCentered(x + panelW * 0.5f, ty, title, ts, 1.0f, 0.9f, 0.4f);
    ty += lineH(ts) + 4.0f * s;

    if (beamHitsMirror) {
        // The diagram draws both angles the same size; the numbers below are the measured ones.
        hudReflectionDiagram(x + panelW * 0.5f, ty + diagramR + 14.0f * s, diagramR, incidenceDeg, ts * 0.8f);
        ty += diagramR * 2.0f + 30.0f * s;
    }
    hudText(x + 12.0f * s, ty, line1, ts, 1.0f, 0.55f, 0.5f);
    ty += lineH(ts);
    hudText(x + 12.0f * s, ty, line2, ts, beamHitsMirror ? 1.0f : 0.8f, beamHitsMirror ? 0.55f : 0.8f, beamHitsMirror ? 0.5f : 0.8f);
}
