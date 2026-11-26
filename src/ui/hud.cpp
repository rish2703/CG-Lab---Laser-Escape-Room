// hud.cpp - 2D text with stb_easy_font (builds each letter from small quads).
#include "ui/hud.h"
#include "gfx/gl.h"
#include "stb_easy_font.h"      // third_party/stb_easy_font.h (header only, no setup needed)
#include <string>
#include <cmath>

void hudBegin(int width, int height) {
    // Save lighting/depth/colour state, then turn lighting and depth test off for 2D drawing.
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);   // colour buffer bit: blend function
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    // Orthographic projection in pixels. Top and bottom are swapped so y grows DOWNWARD.
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void hudEnd() {
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

// Draws the text once at the current position with the current colour.
static void drawStbText(const char* text) {
    static char buffer[99999];                    // vertex data produced by stb_easy_font
    int quads = stb_easy_font_print(0, 0, (char*)text, nullptr, buffer, sizeof(buffer));
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, buffer);     // 16 bytes per vertex: x, y, z, colour
    glDrawArrays(GL_QUADS, 0, quads * 4);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void hudCrosshair(int width, int height, bool targeted) {
    const float cx = width * 0.5f, cy = height * 0.5f;
    const float gap = 4.0f, len = 10.0f;               // four short arms with a gap in the middle
    glLineWidth(2.0f);
    // Dark copy first (1 px offset) so the crosshair is visible on bright and dark surfaces alike.
    for (int pass = 0; pass < 2; ++pass) {
        float o = (pass == 0) ? 1.0f : 0.0f;
        if (pass == 0)       glColor3f(0.0f, 0.0f, 0.0f);
        else if (targeted)   glColor3f(0.3f, 1.0f, 0.4f);
        else                 glColor3f(1.0f, 1.0f, 1.0f);
        glBegin(GL_LINES);
        glVertex2f(cx - gap - len + o, cy + o); glVertex2f(cx - gap + o, cy + o);   // left
        glVertex2f(cx + gap + o,       cy + o); glVertex2f(cx + gap + len + o, cy + o);   // right
        glVertex2f(cx + o, cy - gap - len + o); glVertex2f(cx + o, cy - gap + o);   // up
        glVertex2f(cx + o, cy + gap + o);       glVertex2f(cx + o, cy + gap + len + o);   // down
        glEnd();
    }
    glLineWidth(1.0f);
}

float hudTextWidth(const char* text, float scale) {
    return (float)stb_easy_font_width((char*)text) * scale;
}

void hudPanel(float x, float y, float width, float height, float alpha) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, alpha);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
    glDisable(GL_BLEND);
    glColor3f(0.55f, 0.65f, 0.75f);                         // thin border
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
}

// An arrow head at point p, pointing along the unit direction (dx, dy).
static void arrowHead(float px, float py, float dx, float dy, float size) {
    const float spread = 0.45f;                              // about 26 degrees either side of the shaft
    float c = std::cos(spread), s = std::sin(spread);
    // Rotate the BACKWARD direction (-dx, -dy) by +-spread to get the two barbs.
    float bx = -dx, by = -dy;
    glBegin(GL_LINES);
    glVertex2f(px, py); glVertex2f(px + (bx * c - by * s) * size, py + (bx * s + by * c) * size);
    glVertex2f(px, py); glVertex2f(px + (bx * c + by * s) * size, py + (-bx * s + by * c) * size);
    glEnd();
}

void hudReflectionDiagram(float cx, float cy, float r, float angleDeg, float ts) {
    const float a = angleDeg * 3.14159265f / 180.0f;
    const float sx = std::sin(a), cy1 = std::cos(a);        // direction of the rays, measured from the vertical normal
    glLineWidth(2.0f);

    // Mirror surface (horizontal line) with a few hatch marks underneath = the non-reflecting back.
    glColor3f(0.65f, 0.85f, 0.95f);
    glBegin(GL_LINES);
    glVertex2f(cx - r, cy); glVertex2f(cx + r, cy);
    glEnd();
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = -4; i <= 4; ++i) {
        float x = cx + i * r * 0.22f;
        glVertex2f(x, cy); glVertex2f(x - r * 0.12f, cy + r * 0.14f);
    }
    glEnd();

    // Normal: dashed vertical line standing on the mirror.
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(2, 0x00FF);
    glColor3f(0.75f, 0.75f, 0.75f);
    glBegin(GL_LINES);
    glVertex2f(cx, cy); glVertex2f(cx, cy - r);
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    // Incoming ray (from the upper left to the mirror) and reflected ray (to the upper right).
    glLineWidth(2.0f);
    glColor3f(1.0f, 0.4f, 0.35f);
    glBegin(GL_LINES);
    glVertex2f(cx - r * sx, cy - r * cy1); glVertex2f(cx, cy);          // incoming
    glVertex2f(cx, cy);                    glVertex2f(cx + r * sx, cy - r * cy1);   // reflected
    glEnd();
    // Arrow heads: incoming ray points DOWN to the mirror (direction (sx, cy1)); reflected points UP-right (sx, -cy1).
    arrowHead(cx - r * sx * 0.45f, cy - r * cy1 * 0.45f, sx, cy1, r * 0.22f);
    arrowHead(cx + r * sx, cy - r * cy1, sx, -cy1, r * 0.22f);

    // Arcs between the normal and each ray: the two equal angles.
    glLineWidth(1.0f);
    glColor3f(1.0f, 0.9f, 0.4f);
    const float ar = r * 0.42f;
    const int steps = 12;
    glBegin(GL_LINE_STRIP);                                              // incoming side (left of the normal)
    for (int i = 0; i <= steps; ++i) { float t = -a * i / steps; glVertex2f(cx + ar * std::sin(t), cy - ar * std::cos(t)); }
    glEnd();
    glBegin(GL_LINE_STRIP);                                              // reflected side (right of the normal)
    for (int i = 0; i <= steps; ++i) { float t = a * i / steps; glVertex2f(cx + ar * std::sin(t), cy - ar * std::cos(t)); }
    glEnd();

    // Label for the dashed line (the built-in font is ASCII only). The two rays are explained
    // by the text next to the diagram, so they need no labels (they would collide at small angles).
    hudTextCentered(cx, cy - r - 12.0f * ts, "normal", ts, 0.8f, 0.8f, 0.8f);
}

void hudBar(float x, float y, float w, float h, float fraction, float r, float g, float b) {
    fraction = fraction < 0.0f ? 0.0f : (fraction > 1.0f ? 1.0f : fraction);
    glColor3f(0.08f, 0.09f, 0.10f);                         // track
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
    glColor3f(r, g, b);                                     // fill
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w * fraction, y); glVertex2f(x + w * fraction, y + h); glVertex2f(x, y + h);
    glEnd();
    glColor3f(0.55f, 0.65f, 0.75f);                         // border
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void hudDim(int width, int height, float alpha) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);      // normal transparency
    glColor4f(0.0f, 0.0f, 0.0f, alpha);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f((float)width, 0);
    glVertex2f((float)width, (float)height);
    glVertex2f(0, (float)height);
    glEnd();
    glDisable(GL_BLEND);
}

float hudParagraph(float x, float y, float maxWidth, const char* text, float scale,
                   float r, float g, float b, bool centered) {
    const float lineHeight = 13.0f * scale;
    std::string line, word;
    std::string all = text;
    all.push_back(' ');                                       // makes the last word end like the others

    auto flush = [&]() {
        if (line.empty()) return;
        if (centered) hudTextCentered(x, y, line.c_str(), scale, r, g, b);
        else          hudText(x, y, line.c_str(), scale, r, g, b);
        y += lineHeight;
        line.clear();
    };
    for (char c : all) {
        if (c != ' ') { word.push_back(c); continue; }
        if (word.empty()) continue;
        std::string trial = line.empty() ? word : line + " " + word;
        if (!line.empty() && (float)stb_easy_font_width((char*)trial.c_str()) * scale > maxWidth)
            flush();                                          // the word does not fit: start a new line
        line = line.empty() ? word : line + " " + word;
        word.clear();
    }
    flush();
    return y;
}

void hudTextCentered(float x, float y, const char* text, float scale, float r, float g, float b) {
    float w = (float)stb_easy_font_width((char*)text) * scale;    // width of the line in pixels
    hudText(x - w * 0.5f, y, text, scale, r, g, b);
}

void hudText(float x, float y, const char* text, float scale, float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(scale, scale, 1.0f);

    glColor3f(0.0f, 0.0f, 0.0f);                  // dark copy shifted by 1 px: keeps text readable on any background
    glPushMatrix();
    glTranslatef(1.0f, 1.0f, 0.0f);
    drawStbText(text);
    glPopMatrix();

    glColor3f(r, g, b);
    drawStbText(text);
    glPopMatrix();
}
