// screens.cpp - title, pause, ending, help and the physics readout. See screens.h.
#include "ui/screens.h"
#include "ui/hud.h"
#include <algorithm>
#include <cstdio>
#include <vector>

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
    s_buttonW = 250.0f * s; s_buttonH = 44.0f * s; s_buttonGap = 30.0f * s; s_buttonTop = y;
    s_titleW = w; s_titleH = h;
    const char* titles[2] = { "LEVEL 1", "LEVEL 2" };
    for (int i = 0; i < 2; ++i) {
        float x, by, bw, bh;
        buttonRect(i, cx, x, by, bw, bh);
        const bool on = (hover == i);
        hudPanel(x, by, bw, bh, on ? 0.9f : 0.55f);
        if (on) hudPanel(x + 1.0f, by + 1.0f, bw - 2.0f, bh - 2.0f, 0.0f);          // double border = highlighted
        float tr = on ? 1.0f : 0.4f, tg = on ? 0.95f : 1.0f, tb = on ? 0.4f : 0.5f;
        const float ts = 1.4f * s;
        hudTextCentered(x + bw * 0.5f, by + (bh - 8.0f * ts) * 0.5f, titles[i], ts, tr, tg, tb);   // centred in the button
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

void drawHelpOverlay(int w, int h, bool level2) {
    const float s = uiScale(w, h);
    const float cx = w * 0.5f;
    hudDim(w, h, 0.85f);

    const float textW = w * 0.72f, left = cx - textW * 0.5f;
    const float ts = 0.95f * s;                                  // text size of the lists

    float y = h * 0.06f;
    hudTextCentered(cx, y, "HOW TO PLAY", 2.4f * s, 1.0f, 0.9f, 0.4f);
    y += 32.0f * s;
    hudPanel(left, y, textW, 2.0f, 0.5f);                        // a thin divider line
    y += 12.0f * s;

    // ---- controls: only the basics, in two columns
    hudText(left, y, "CONTROLS", 1.1f * s, 0.6f, 0.85f, 1.0f);
    y += lineH(1.1f * s) + 4.0f * s;
    const float col2 = left + textW * 0.5f;
    hudText(left, y, "W A S D    move", ts, 0.88f, 0.88f, 0.88f);
    hudText(col2, y, "Mouse    look", ts, 0.88f, 0.88f, 0.88f);
    y += lineH(ts);
    hudText(left, y, "Q / E      turn mirror", ts, 0.88f, 0.88f, 0.88f);
    if (level2) hudText(col2, y, "Z / C    slide mirror", ts, 0.88f, 0.88f, 0.88f);
    y += lineH(ts);
    if (level2) {
        hudText(left, y, "T          use terminal", ts, 0.88f, 0.88f, 0.88f);
        y += lineH(ts);
    }
    hudText(left, y, "F          flashlight", ts, 0.88f, 0.88f, 0.88f);
    hudText(col2, y, "H        close help", ts, 0.88f, 0.88f, 0.88f);
    y += lineH(ts) + 10.0f * s;

    hudPanel(left, y, textW, 2.0f, 0.5f);
    y += 12.0f * s;

    // ---- how the beam behaves: one short line each
    hudText(left, y, "HOW THE BEAM BEHAVES", 1.1f * s, 0.6f, 0.85f, 1.0f);
    y += lineH(1.1f * s) + 4.0f * s;
    std::vector<const char*> facts = {
        "Mirror: the beam leaves at the same angle it arrived, measured from the normal.",
        "Turn a mirror by x and the reflected beam turns by 2x.",
        "Only the shiny front of a mirror reflects; the back absorbs the beam.",
    };
    if (level2) {
        facts.push_back("Beam splitter: sends half the light each way, so each beam is half as bright.");
        facts.push_back("Rails: sliding moves where the beam lands; turning changes where it points.");
        facts.push_back("Node: the beam must stay on it for half a second to count.");
    }
    facts.push_back("Real use: periscopes, solar mirror trackers, laser scanners, optical networks.");
    for (const char* line : facts) {
        y = hudParagraph(left, y, textW, line, ts, 0.92f, 0.92f, 0.92f, false);
        y += 3.0f * s;
    }
    y += 12.0f * s;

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

void drawQuestionOverlay(int w, int h, const TerminalQuestion& q, bool wrong) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    hudDim(w, h, 0.6f);

    const float pw = w * 0.70f, ph = std::min((float)h - 20.0f, 400.0f * s);
    const float px = cx - pw * 0.5f, py = h * 0.5f - ph * 0.5f;
    hudPanel(px, py, pw, ph, 0.88f);

    float y = py + 14.0f * s;
    hudTextCentered(cx, y, "TERMINAL: BEAM CALIBRATION", 1.5f * s, 1.0f, 0.85f, 0.3f);
    y += 34.0f * s;

    // The question itself, wrapped to the panel width.
    y = hudParagraph(cx, y, pw * 0.88f, q.text.c_str(), 1.1f * s, 1.0f, 1.0f, 1.0f, true);
    y += 14.0f * s;

    char line[160];
    for (int i = 0; i < 3; ++i) {
        std::snprintf(line, sizeof(line), "%d     %s %s", i + 1, formatQuestionValue(q.options[i], q.decimals).c_str(), q.unit.c_str());
        hudTextCentered(cx, y, line, 1.4f * s, 0.5f, 0.9f, 1.0f);
        y += lineH(1.4f * s) + 6.0f * s;
    }
    y += 6.0f * s;
    if (wrong) {
        y = hudParagraph(cx, y, pw * 0.88f, q.hint.c_str(), s, 1.0f, 0.45f, 0.4f, true);
        hudTextCentered(cx, y + 2.0f * s, "Try again.", s, 1.0f, 0.45f, 0.4f);
    }
    hudTextCentered(cx, py + ph - 24.0f * s, "Press 1, 2 or 3 to answer     T or Esc to close", 0.9f * s, 0.65f, 0.65f, 0.65f);
}

void drawExplanationOverlay(int w, int h, const Explanation& ex) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    hudDim(w, h, 0.75f);

    const float pw = w * 0.80f, ph = (float)h - 24.0f;
    const float px = cx - pw * 0.5f, py = 12.0f;
    hudPanel(px, py, pw, ph, 0.9f);
    const float inner = pw - 40.0f * s, left = px + 20.0f * s;
    const float ts = 0.85f * s;                                   // text size of the body

    float y = py + 12.0f * s;
    hudTextCentered(cx, y, ex.title.c_str(), 2.0f * s, 0.4f, 1.0f, 0.5f);
    y += 28.0f * s;
    hudTextCentered(cx, y, "HERE IS THE SOLUTION YOU BUILT", 1.0f * s, 0.6f, 0.85f, 1.0f);
    y += lineH(s) + 8.0f * s;
    hudPanel(left, y, inner, 2.0f, 0.5f);                         // thin divider
    y += 10.0f * s;

    // One block per mirror: how it was set, and what the beam did there.
    char line[240];
    for (const ExplainMirror& m : ex.mirrors) {
        if (m.onRail)
            std::snprintf(line, sizeof(line), "%s: turned to %.0f deg, slid %.1f m along its rail (step %d of %d)",
                          m.name.c_str(), m.yawDeg, m.railMetres, m.slideStep, m.slideSteps);
        else
            std::snprintf(line, sizeof(line), "%s: turned to %.0f deg", m.name.c_str(), m.yawDeg);
        hudText(left, y, line, ts * 1.1f, 1.0f, 0.9f, 0.4f);
        y += lineH(ts * 1.1f);
        std::snprintf(line, sizeof(line), "   The beam arrived at %.0f deg and left at %.0f deg (measured from the normal). It turned by %.0f deg.",
                      m.incidenceDeg, m.reflectionDeg, m.beamTurnDeg);
        hudText(left, y, line, ts, 0.9f, 0.9f, 0.9f);
        y += lineH(ts) + 7.0f * s;
    }
    hudPanel(left, y, inner, 2.0f, 0.5f);
    y += 10.0f * s;

    y = hudParagraph(left, y, inner, ex.theory.c_str(), ts, 0.92f, 0.92f, 0.92f, false);
    y += 8.0f * s;
    y = hudParagraph(left, y, inner, ex.note.c_str(), ts, 0.7f, 0.95f, 1.0f, false);

    hudTextCentered(cx, py + ph - 8.0f * s - lineH(1.2f * s), "Press ENTER or right-click to continue", 1.2f * s, 1.0f, 1.0f, 1.0f);
}

void drawFactBanner(int w, int h, const char* text) {
    const float s = uiScale(w, h), cx = w * 0.5f;
    const float bw = w * 0.7f;
    const float by = h * 0.72f;
    hudPanel(cx - bw * 0.5f - 8.0f, by - 8.0f, bw + 16.0f, 3.0f * lineH(s) + 16.0f * s, 0.7f);
    hudTextCentered(cx, by, "REAL WORLD", 0.9f * s, 0.4f, 1.0f, 0.5f);
    hudParagraph(cx, by + lineH(s) + 2.0f * s, bw, text, s, 0.9f, 1.0f, 0.9f, true);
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
