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

// Where the level buttons were drawn the last time (needed to find the button under the mouse).
static float s_buttonTop = 0.0f, s_buttonW = 0.0f, s_buttonH = 0.0f, s_buttonGap = 0.0f;
static int   s_titleW = 0, s_titleH = 0;

static void buttonRect(int index, float cx, float& x, float& y, float& bw, float& bh) {
    bw = s_buttonW; bh = s_buttonH; y = s_buttonTop;
    x = (index == 0) ? cx - bw - s_buttonGap * 0.5f : cx + s_buttonGap * 0.5f;
}

int titleButtonAt(int w, int h, float px, float py) {
    if (w != s_titleW || h != s_titleH) return -1;                // the title screen has not been drawn at this size
    for (int i = 0; i < 2; ++i) {
        float x, y, bw, bh;
        buttonRect(i, w * 0.5f, x, y, bw, bh);
        if (px >= x && px <= x + bw && py >= y && py <= y + bh) return i;
    }
    return -1;
}

void drawTitleScreen(int w, int h, int hover) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    hudDim(w, h, 0.65f);

    float y = h * 0.06f;
    hudTextCentered(cx, y, "LASER ESCAPE ROOM", 3.0f * s, 1.0f, 0.35f, 0.3f);
    y += 34.0f * s;
    hudTextCentered(cx, y, "An interactive optics trainer", 1.2f * s, 0.8f, 0.9f, 1.0f);
    y += 26.0f * s;

    y = hudParagraph(cx, y, w * 0.62f,
        "The lab's power has failed. Redirect the emergency laser to the sensor to restore power "
        "and unlock the exit.", s, 0.92f, 0.92f, 0.92f, true);
    y += 12.0f * s;

    hudTextCentered(cx, y, "HOW TO PLAY", 1.1f * s, 1.0f, 0.9f, 0.4f);
    y += lineH(1.1f * s) + 4.0f * s;
    y = hudParagraph(cx, y, w * 0.7f,
        "1.  Find the red laser and the green sensor(s) on the walls.",
        s, 0.85f, 0.85f, 0.85f, true);
    y = hudParagraph(cx, y, w * 0.7f,
        "2.  Aim the crosshair at a mirror and turn it with Q and E (Level 2: slide it with Z and C) so the beam reaches every sensor.",
        s, 0.85f, 0.85f, 0.85f, true);
    y = hudParagraph(cx, y, w * 0.7f,
        "3.  When the sensors light up the door opens: walk into the exit.",
        s, 0.85f, 0.85f, 0.85f, true);
    y += 14.0f * s;

    // Two level buttons side by side.
    s_buttonW = 250.0f * s; s_buttonH = 50.0f * s; s_buttonGap = 30.0f * s; s_buttonTop = y;
    s_titleW = w; s_titleH = h;
    const char* titles[2] = { "1   LEVEL 1", "2   LEVEL 2" };
    const char* names[2]  = { "Backup line", "Recalibration" };
    for (int i = 0; i < 2; ++i) {
        float x, by, bw, bh;
        buttonRect(i, cx, x, by, bw, bh);
        const bool on = (hover == i);
        hudPanel(x, by, bw, bh, on ? 0.9f : 0.55f);
        if (on) hudPanel(x + 1.0f, by + 1.0f, bw - 2.0f, bh - 2.0f, 0.0f);          // double border = highlighted
        float tr = on ? 1.0f : 0.4f, tg = on ? 0.95f : 1.0f, tb = on ? 0.4f : 0.5f;
        hudTextCentered(x + bw * 0.5f, by + 7.0f * s, titles[i], 1.3f * s, tr, tg, tb);
        hudTextCentered(x + bw * 0.5f, by + 7.0f * s + lineH(1.3f * s), names[i], 0.95f * s, 0.8f, 0.85f, 0.9f);
    }
    y += s_buttonH + 10.0f * s;
    hudTextCentered(cx, y, "Click a level or press 1 / 2 (ENTER = Level 1). Level 1 leads on into Level 2.", s, 0.9f, 0.9f, 0.9f);
    y += lineH(s) + 6.0f * s;
    hudTextCentered(cx, y, "Press H at any time for the controls and the law of reflection", 0.85f * s, 0.7f, 0.7f, 0.7f);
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
        "GOAL: send the laser to every green sensor. Level 1: bounce the beam off two mirrors around the pillar. "
        "Level 2: power the laser at the terminal (T), then slide and turn two mirrors so the beam splitter's two beams light both nodes. "
        "When the sensors light up, the door opens: walk into the exit.",
        s, 0.92f, 0.92f, 0.92f, false);
    y += 10.0f * s;

    hudText(left, y, "CONTROLS", 1.1f * s, 0.6f, 0.85f, 1.0f);
    y += lineH(1.1f * s);
    const char* controls[] = {
        "W A S D            move",
        "Mouse              look around",
        "Q / E              turn the mirror under the crosshair by 5 degrees (hold to repeat)",
        "Z / C              slide a mirror along its rail (Level 2, hold to repeat)",
        "T                  use the terminal when you are close to it (Level 2)",
        "1 / 2 / 3          answer the terminal question",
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

void drawQuestionOverlay(int w, int h, int incidenceDeg, const int options[3], bool wrong) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    hudDim(w, h, 0.6f);

    const float pw = w * 0.62f, ph = 330.0f * s;
    const float px = cx - pw * 0.5f, py = h * 0.5f - ph * 0.5f;
    hudPanel(px, py, pw, ph, 0.85f);

    float y = py + 14.0f * s;
    hudTextCentered(cx, y, "TERMINAL: BEAM CALIBRATION", 1.5f * s, 1.0f, 0.85f, 0.3f);
    y += 34.0f * s;

    char line[160];
    std::snprintf(line, sizeof(line), "The beam hits the splitter at %d degrees to its normal.", incidenceDeg);
    hudTextCentered(cx, y, line, s, 0.92f, 0.92f, 0.92f);
    y += lineH(s) + 4.0f * s;
    hudTextCentered(cx, y, "What is the angle of reflection?", 1.2f * s, 1.0f, 1.0f, 1.0f);
    y += lineH(1.2f * s) + 18.0f * s;

    for (int i = 0; i < 3; ++i) {
        std::snprintf(line, sizeof(line), "%d     %d degrees", i + 1, options[i]);
        hudTextCentered(cx, y, line, 1.4f * s, 0.5f, 0.9f, 1.0f);
        y += lineH(1.4f * s) + 8.0f * s;
    }
    y += 6.0f * s;
    if (wrong) {
        hudTextCentered(cx, y, "Not quite. The angle of reflection equals the angle of incidence.", s, 1.0f, 0.45f, 0.4f);
        y += lineH(s) + 2.0f * s;
        hudTextCentered(cx, y, "Try again.", s, 1.0f, 0.45f, 0.4f);
    }
    hudTextCentered(cx, py + ph - 24.0f * s, "Press 1, 2 or 3 to answer     T or Esc to close", 0.9f * s, 0.65f, 0.65f, 0.65f);
}

void drawLevel2Status(int w, int h, int caseNumber, int caseTotal, bool nodeA, bool nodeB, float hold) {
    const float s = uiScale(w, h);
    const float ts = 0.9f * s;
    float x = 10.0f, y = 10.0f;
    char line[120];
    std::snprintf(line, sizeof(line), "LEVEL 2: Recalibration     CASE %d / %d     H = help", caseNumber, caseTotal);
    hudText(x, y, line, ts, 0.85f, 0.85f, 0.85f);
    y += lineH(ts) + 2.0f * s;

    // Node A and Node B: green when lit, red when dark.
    hudText(x, y, nodeA ? "NODE A: LIT" : "NODE A: dark", ts, nodeA ? 0.3f : 1.0f, nodeA ? 1.0f : 0.45f, nodeA ? 0.4f : 0.4f);
    float x2 = x + hudTextWidth("NODE A: dark  ", ts) + 14.0f * s;
    hudText(x2, y, nodeB ? "NODE B: LIT" : "NODE B: dark", ts, nodeB ? 0.3f : 1.0f, nodeB ? 1.0f : 0.45f, nodeB ? 0.4f : 0.4f);
    y += lineH(ts) + 4.0f * s;

    // While both nodes are lit, a bar fills: they must stay lit without a break.
    if (hold > 0.0f) {
        hudBar(x, y, 170.0f * s, 10.0f * s, hold, 0.3f, 0.95f, 0.4f);
        hudText(x + 178.0f * s, y - 2.0f * s, "hold steady", 0.8f * s, 0.7f, 1.0f, 0.7f);
    }
}
