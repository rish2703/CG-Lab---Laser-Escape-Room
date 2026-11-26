// props.cpp - room, obstacles, door and placeholder mirrors. See props.h.
#include "gfx/props.h"
#include "gfx/draw.h"
#include "gfx/gl.h"

// Cell size of the lit surfaces (metres). Small cells = smoother flashlight spot.
static const float CELL = 0.5f;

static int cells(float length) {
    int n = (int)(length / CELL + 0.5f);
    return n < 1 ? 1 : n;
}

void drawRoomShell(const Room& room) {
    const Vec3 a = room.bounds.min, b = room.bounds.max;
    const float sx = b.x - a.x, sy = b.y - a.y, sz = b.z - a.z;
    const int nx = cells(sx), ny = cells(sy), nz = cells(sz);

    // For every surface: u x v must point along the normal, and the normal
    // points INTO the room (that is the side we look at and light).

    // Floor (y = min), normal +Y
    glColor3f(0.22f, 0.24f, 0.28f);
    drawGridQuad({ a.x, a.y, a.z }, { 0, 0, sz }, { sx, 0, 0 }, nz, nx, { 0, 1, 0 });

    // Ceiling (y = max), normal -Y
    glColor3f(0.16f, 0.17f, 0.20f);
    drawGridQuad({ a.x, b.y, a.z }, { sx, 0, 0 }, { 0, 0, sz }, nx, nz, { 0, -1, 0 });

    // Walls: dark metal
    glColor3f(0.30f, 0.33f, 0.38f);
    // North wall (z = min), normal +Z
    drawGridQuad({ a.x, a.y, a.z }, { sx, 0, 0 }, { 0, sy, 0 }, nx, ny, { 0, 0, 1 });
    // South wall (z = max), normal -Z
    drawGridQuad({ b.x, a.y, b.z }, { -sx, 0, 0 }, { 0, sy, 0 }, nx, ny, { 0, 0, -1 });
    // West wall (x = min), normal +X
    drawGridQuad({ a.x, a.y, b.z }, { 0, 0, -sz }, { 0, sy, 0 }, nz, ny, { 1, 0, 0 });
    // East wall (x = max), normal -X
    drawGridQuad({ b.x, a.y, a.z }, { 0, 0, sz }, { 0, sy, 0 }, nz, ny, { -1, 0, 0 });
}

void drawObstacles(const Level& level) {
    // First obstacle(s) are the pillar, the rest are alcove walls. Same material for now.
    glColor3f(0.45f, 0.47f, 0.52f);
    for (const Box& b : level.obstacles)
        drawBox(b.min, b.max);
}

void drawDoor(const Door& door, float openAmount) {
    const Box& b = door.closedBox;
    float lift = openAmount * (b.max.y - b.min.y);          // slides UP by its own height
    glPushMatrix();
    glTranslatef(0.0f, lift, 0.0f);
    glColor3f(0.75f, 0.45f, 0.10f);                         // hazard orange
    drawBox(b.min, b.max);
    glPopMatrix();
}

void drawMirrorPlaceholder(const Mirror& m) {
    glPushMatrix();
    glTranslatef(m.pos.x, 0.0f, m.pos.z);                   // 1) move to the stand position
    glRotatef(m.yawDeg, 0.0f, 1.0f, 0.0f);                  // 2) turn about the vertical axis

    // Stand: a post from the floor up to the glass (does not turn visibly; it is a thin box).
    glColor3f(0.20f, 0.20f, 0.22f);
    drawBox({ -0.15f, 0.0f, -0.15f }, { 0.15f, 0.4f, 0.15f });

    // Glass panel: 1.2 m wide, 1.6 m tall, 0.04 m thick, from 0.4 m up to 2.0 m.
    // Local +Z is the reflective front face (PLAN.md section 8).
    glColor3f(0.55f, 0.80f, 0.90f);
    drawBox({ -m.width * 0.5f, 0.4f, -0.02f }, { m.width * 0.5f, 0.4f + m.height, 0.02f });
    glPopMatrix();
}
