// hud.cpp - 2D text with stb_easy_font (builds each letter from small quads).
#include "ui/hud.h"
#include "gfx/gl.h"
#include "stb_easy_font.h"      // third_party/stb_easy_font.h (header only, no setup needed)

void hudBegin(int width, int height) {
    // Save lighting/depth/colour state, then turn lighting and depth test off for 2D drawing.
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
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
