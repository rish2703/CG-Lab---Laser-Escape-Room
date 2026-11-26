// props.cpp - room, obstacles, door, mirrors, emitter, sensor and lab dressing.
// See props.h. Coordinates are metres; Y is up.
#include "gfx/props.h"
#include "gfx/draw.h"
#include "gfx/gl.h"
#include "core/effects.h"      // hash01: repeatable pseudo-random numbers (LED patterns)
#include "stb_easy_font.h"     // third_party: also used for 3D text on the status panel
#include <cmath>

// Cell size of the lit surfaces (metres). Small cells = smoother flashlight spot.
static const float CELL = 0.5f;

static int cells(float length) {
    int n = (int)(length / CELL + 0.5f);
    return n < 1 ? 1 : n;
}

// ------------------------------------------------------------------ helpers
// Glowing things ignore lights: draw them with a plain colour. Push/pop the
// attribute stack so lighting and colour are restored afterwards.
static void beginEmissive() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
}
static void endEmissive() { glPopAttrib(); }

// Box given by a centre and a size (convenient for small details).
static void boxAt(float cx, float cy, float cz, float sx, float sy, float sz) {
    drawBox({ cx - sx * 0.5f, cy - sy * 0.5f, cz - sz * 0.5f },
            { cx + sx * 0.5f, cy + sy * 0.5f, cz + sz * 0.5f });
}

// Cylinder lying along an axis, starting at (x, y, z) and running `length` metres.
// drawCylinder stands along +Y, so we turn it first (rotation about Z: +Y -> +X; about X: +Y -> +Z).
static void pipeAlongX(float x, float y, float z, float length, float radius) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(-90.0f, 0, 0, 1);
    drawCylinder(radius, length, 16);
    glPopMatrix();
}
static void pipeAlongZ(float x, float y, float z, float length, float radius) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(90.0f, 1, 0, 0);
    drawCylinder(radius, length, 16);
    glPopMatrix();
}
static void pipeAlongY(float x, float y, float z, float length, float radius) {
    glPushMatrix();
    glTranslatef(x, y, z);
    drawCylinder(radius, length, 16);
    glPopMatrix();
}

// ------------------------------------------------------------------ room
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
    // The pillar and the alcove walls. Same material for now.
    glColor3f(0.45f, 0.47f, 0.52f);
    for (const Box& b : level.obstacles)
        drawBox(b.min, b.max);
}

void drawDoor(const Door& door, float openAmount) {
    const Box& b = door.closedBox;
    float lift = openAmount * (b.max.y - b.min.y);          // slides UP by its own height
    float cx = (b.min.x + b.max.x) * 0.5f, cz = (b.min.z + b.max.z) * 0.5f;
    float w  = b.max.x - b.min.x,          d  = b.max.z - b.min.z;
    glPushMatrix();
    glTranslatef(0.0f, lift, 0.0f);
    glColor3f(0.75f, 0.45f, 0.10f);                         // hazard orange panel
    drawBox(b.min, b.max);
    glColor3f(0.12f, 0.12f, 0.14f);                         // two dark bands, slightly proud of both faces
    boxAt(cx, 0.35f, cz, w, 0.14f, d + 0.02f);
    boxAt(cx, 1.95f, cz, w, 0.14f, d + 0.02f);
    glPopMatrix();
}

// ------------------------------------------------------------------ mirror
// Rotation (about Y, in degrees) that turns the local +X axis along the rail from railA to railB.
// glRotatef(theta, 0,1,0) maps +X to (cos theta, 0, -sin theta), so theta = atan2(-dz, dx).
static float railAngleDeg(const Mirror& m) {
    Vec3 d = m.railB - m.railA;
    return degrees(std::atan2(-d.z, d.x));
}

void drawMirror(const Mirror& m, bool targeted) {
    const float w = m.width, h = m.height;
    const float y0 = 0.4f;                                  // glass starts 0.4 m above the floor
    const float bar = 0.05f;                                // frame bar width
    const bool splitter = (m.kind == MirrorKind::Splitter);

    // A mirror on a rail stands on a small carriage that slides along the rail (it does NOT turn with
    // the mirror: it is aligned with the rail).
    if (m.hasRail()) {
        glPushMatrix();
        glTranslatef(m.pos.x, 0.0f, m.pos.z);
        glRotatef(railAngleDeg(m), 0.0f, 1.0f, 0.0f);
        glColor3f(0.30f, 0.32f, 0.36f);
        drawBox({ -0.35f, 0.0f, -0.30f }, { 0.35f, 0.06f, 0.30f });
        glColor3f(0.85f, 0.65f, 0.15f);                     // a yellow stripe on the carriage
        drawBox({ -0.36f, 0.02f, -0.05f }, { 0.36f, 0.045f, 0.05f });
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(m.pos.x, 0.0f, m.pos.z);                   // 1) move to the stand position
    glRotatef(m.yawDeg, 0.0f, 1.0f, 0.0f);                  // 2) turn about the vertical axis
    // (order matters: with rotate first the mirror would swing around the world origin)

    // Stand: round base plate and a post up to the frame.
    glColor3f(0.18f, 0.19f, 0.22f);
    drawCylinder(0.3f, 0.04f, 24);
    drawCylinder(0.05f, y0, 12);

    // Frame: 4 bars around the glass. Highlighted when targeted; a splitter has a teal frame.
    if (targeted)      glColor3f(1.0f, 0.85f, 0.2f);
    else if (splitter) glColor3f(0.16f, 0.42f, 0.48f);
    else               glColor3f(0.25f, 0.27f, 0.30f);
    boxAt(0, y0 + bar * 0.5f,     0.0f, w, bar, 0.07f);                       // bottom
    boxAt(0, y0 + h - bar * 0.5f, 0.0f, w, bar, 0.07f);                       // top
    boxAt(-w * 0.5f + bar * 0.5f, y0 + h * 0.5f, 0.0f, bar, h, 0.07f);        // left
    boxAt( w * 0.5f - bar * 0.5f, y0 + h * 0.5f, 0.0f, bar, h, 0.07f);        // right

    if (!splitter) {
        // Back plate (dark metal): this is the side that does NOT reflect.
        glColor3f(0.14f, 0.15f, 0.17f);
        drawBox({ -w * 0.5f + bar, y0 + bar, -0.035f }, { w * 0.5f - bar, y0 + h - bar, -0.01f });

        // Glass: its front face (+Z) is slightly recessed behind the frame front.
        glColor3f(0.65f, 0.85f, 0.95f);
        drawBox({ -w * 0.5f + bar, y0 + bar, -0.01f }, { w * 0.5f - bar, y0 + h - bar, 0.015f });
    }
    // (a splitter's translucent glass is drawn later by drawSplitterGlass, after all opaque things)
    glPopMatrix();
}

void drawSplitterGlass(const Mirror& m) {
    const float w = m.width, h = m.height, y0 = 0.4f, bar = 0.05f;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);       // normal transparency: new colour x alpha + old x (1 - alpha)
    glDepthMask(GL_FALSE);                                   // see through it, and do not hide what is drawn after it

    glPushMatrix();
    glTranslatef(m.pos.x, 0.0f, m.pos.z);
    glRotatef(m.yawDeg, 0.0f, 1.0f, 0.0f);
    glColor4f(0.55f, 0.85f, 1.0f, 0.22f);                    // a faint blue pane
    glBegin(GL_QUADS);
    glVertex3f(-w * 0.5f + bar, y0 + bar, 0.0f);
    glVertex3f( w * 0.5f - bar, y0 + bar, 0.0f);
    glVertex3f( w * 0.5f - bar, y0 + h - bar, 0.0f);
    glVertex3f(-w * 0.5f + bar, y0 + h - bar, 0.0f);
    glEnd();
    glPopMatrix();
    glPopAttrib();
}

void drawRails(const std::vector<Mirror>& mirrors) {
    for (const Mirror& m : mirrors) {
        if (!m.hasRail()) continue;
        Vec3 d = m.railB - m.railA;
        float len = length(d);
        Vec3 mid = (m.railA + m.railB) * 0.5f;

        glPushMatrix();
        glTranslatef(mid.x, 0.0f, mid.z);
        glRotatef(railAngleDeg(m), 0.0f, 1.0f, 0.0f);        // local +X now runs along the rail

        glColor3f(0.12f, 0.13f, 0.15f);                      // the dark bar on the floor
        drawBox({ -len * 0.5f - 0.1f, 0.0f, -0.07f }, { len * 0.5f + 0.1f, 0.025f, 0.07f });
        glColor3f(0.55f, 0.18f, 0.12f);                      // end stops
        drawBox({ -len * 0.5f - 0.14f, 0.0f, -0.12f }, { -len * 0.5f - 0.08f, 0.12f, 0.12f });
        drawBox({  len * 0.5f + 0.08f, 0.0f, -0.12f }, {  len * 0.5f + 0.14f, 0.12f, 0.12f });
        glColor3f(0.40f, 0.43f, 0.48f);                      // a tick mark at every slide step
        for (int i = 0; i <= m.slideSteps; ++i) {
            float x = -len * 0.5f + len * i / m.slideSteps;
            drawBox({ x - 0.008f, 0.025f, -0.05f }, { x + 0.008f, 0.03f, 0.05f });
        }
        glPopMatrix();
    }
}

// ------------------------------------------------------------------ emitter and sensor
void drawEmitter(const Emitter& e, float time) {
    // Body: a box against the wall (the emitter shoots along +X from the west wall).
    glColor3f(0.55f, 0.12f, 0.10f);
    boxAt(e.pos.x, e.pos.y, e.pos.z, 0.2f, 0.3f, 0.3f);              // x from -5.0 to -4.8: flat against the wall
    glColor3f(0.15f, 0.15f, 0.17f);
    boxAt(e.pos.x, e.pos.y + 0.18f, e.pos.z, 0.14f, 0.06f, 0.2f);     // cooling block on top

    // Lens: a glowing red disc on the front face. A disc faces +Y, so turn it to face +X.
    float glow = 0.75f + 0.25f * std::sin(time * 6.0f);
    beginEmissive();
    glColor3f(glow, 0.1f * glow, 0.1f * glow);
    glPushMatrix();
    glTranslatef(e.pos.x + 0.101f, e.pos.y, e.pos.z);        // just in front of the body (avoids z-fighting)
    glRotatef(-90.0f, 0, 0, 1);                              // +Y -> +X
    drawDisc(0.07f, 20);
    glPopMatrix();
    endEmissive();
}

void drawSensor(const Sensor& s, bool lit, float time) {
    // The sensor sits on a wall and faces into the room. Which wall? The nearest one: the larger of |x| and |z|.
    // We draw it in a local frame where it sits on an EAST wall and faces -X, and turn that frame about the
    // vertical axis: glRotatef(theta) maps local -X to (-cos theta, 0, sin theta).
    float theta;
    if (std::fabs(s.pos.x) >= std::fabs(s.pos.z)) theta = (s.pos.x > 0.0f) ? 0.0f : 180.0f;   // east wall / west wall
    else                                          theta = (s.pos.z < 0.0f) ? 90.0f : -90.0f;  // north wall / south wall

    glPushMatrix();
    glTranslatef(s.pos.x, s.pos.y, s.pos.z);
    glRotatef(theta, 0.0f, 1.0f, 0.0f);

    // Back plate, a little bigger than the active area (local +X points into the wall).
    glColor3f(0.17f, 0.18f, 0.21f);
    boxAt(0.05f, 0.0f, 0.0f, 0.1f, s.radius * 2.0f + 0.2f, s.radius * 2.0f + 0.2f);

    // Rings and centre: discs face +Y, rotate +Y -> -X.
    glPushMatrix();
    glTranslatef(-0.001f, 0.0f, 0.0f);
    glRotatef(90.0f, 0, 0, 1);

    glColor3f(0.06f, 0.07f, 0.08f);                          // dark centre (lit normally)
    drawDisc(s.radius * 0.7f, 28);

    beginEmissive();
    if (lit) {                                               // hit: bright, gently pulsing green
        float p = 0.85f + 0.15f * std::sin(time * 8.0f);
        glColor3f(0.3f * p, 1.0f * p, 0.4f * p);
    } else {                                                 // waiting: dim green
        glColor3f(0.05f, 0.35f, 0.12f);
    }
    glTranslatef(0.0f, 0.002f, 0.0f);                        // lift the ring slightly off the centre disc
    drawRing(s.radius * 0.72f, s.radius, 32);
    endEmissive();
    glPopMatrix();
    glPopMatrix();
}

// Freestanding laser turret (Level 2): a fixed pedestal and a head that turns about the vertical axis.
// Object hierarchy: translate to the turret, draw the base, then translate up and rotate the head.
// Beam direction a = (cos a, 0, sin a) and glRotatef(theta, 0,1,0) maps +X to (cos theta, 0, -sin theta),
// so the head is rotated by -a.
void drawTurret(const Emitter& e, float aimYawDeg, bool laserOn, float time) {
    glPushMatrix();
    glTranslatef(e.pos.x, 0.0f, e.pos.z);

    // Fixed base: floor plate, column, top plate.
    glColor3f(0.22f, 0.23f, 0.27f);
    drawCylinder(0.34f, 0.06f, 24);
    drawCylinder(0.20f, 1.0f, 20);
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, 0.0f);
    drawCylinder(0.28f, 0.06f, 24);
    glPopMatrix();
    glColor3f(0.85f, 0.65f, 0.15f);                          // hazard stripe around the column
    glPushMatrix();
    glTranslatef(0.0f, 0.55f, 0.0f);
    drawCylinder(0.205f, 0.08f, 20, false);
    glPopMatrix();

    // Head: moves up to the beam height, then turns with the aim.
    glPushMatrix();
    glTranslatef(0.0f, e.pos.y, 0.0f);
    glRotatef(-aimYawDeg, 0.0f, 1.0f, 0.0f);
    // From here the head is modelled pointing along +X.
    glColor3f(0.55f, 0.12f, 0.10f);
    drawBox({ -0.25f, -0.13f, -0.13f }, { 0.35f, 0.13f, 0.13f });           // body
    glColor3f(0.15f, 0.15f, 0.17f);
    drawBox({ -0.15f, 0.13f, -0.09f }, { 0.20f, 0.19f, 0.09f });            // cooling block on top
    pipeAlongX(0.30f, 0.0f, 0.0f, 0.15f, 0.075f);                           // barrel (from x = 0.30 to 0.45)
    float glow = laserOn ? 0.75f + 0.25f * std::sin(time * 6.0f) : 0.18f;   // dark while the laser is off
    beginEmissive();
    glColor3f(glow, 0.1f * glow, 0.1f * glow);                              // lens on the front of the barrel
    glPushMatrix();
    glTranslatef(0.452f, 0.0f, 0.0f);
    glRotatef(-90.0f, 0, 0, 1);                                             // +Y -> +X
    drawDisc(0.06f, 20);
    glPopMatrix();
    endEmissive();
    glPopMatrix();

    glPopMatrix();
}

// ------------------------------------------------------------------ terminal
// A console facing east (+X, towards the room). Amber and pulsing while it waits for the question
// (faster when the player is close), steady green once the laser is powered.
static void drawTerminal(const Box& b, bool powered, bool nearby, float time) {
    const float cz = (b.min.z + b.max.z) * 0.5f;
    const float fx = b.max.x;                                  // the face the screen is on

    glColor3f(0.20f, 0.22f, 0.26f);
    drawBox(b.min, b.max);                                     // body
    glColor3f(0.12f, 0.13f, 0.16f);
    drawBox({ b.min.x - 0.02f, b.max.y, b.min.z - 0.02f }, { b.max.x + 0.02f, b.max.y + 0.04f, b.max.z + 0.02f });   // top

    // Screen: an emissive panel on the east face, with a few lines of "text" and three buttons below.
    float pulse = powered ? 1.0f : 0.55f + 0.45f * std::sin(time * (nearby ? 8.0f : 3.0f));
    float r, g, bl;
    if (powered) { r = 0.15f; g = 0.85f; bl = 0.30f; }         // green: online
    else         { r = 1.00f; g = 0.65f; bl = 0.10f; }         // amber: waiting
    beginEmissive();
    glColor3f(0.04f * pulse, 0.05f * pulse, 0.04f * pulse);
    boxAt(fx + 0.004f, 0.82f, cz, 0.008f, 0.34f, 0.50f);       // dark glass
    glColor3f(r * pulse, g * pulse, bl * pulse);
    for (int i = 0; i < 4; ++i)
        boxAt(fx + 0.009f, 0.92f - 0.07f * i, cz, 0.004f, 0.02f, 0.34f - 0.07f * (i & 1));
    for (int i = -1; i <= 1; ++i)
        boxAt(fx + 0.008f, 0.58f, cz + 0.14f * i, 0.016f, 0.05f, 0.08f);
    endEmissive();
}

void drawTerminals(const Level& level, bool powered, bool playerNearby, float time) {
    for (const Prop& p : level.props)
        if (p.kind == PropKind::Terminal) drawTerminal(p.box, powered, playerNearby, time);
}

// ------------------------------------------------------------------ lab dressing
static void drawDesk(const Box& b, float time) {
    const float topY = 0.72f;
    const float cx = (b.min.x + b.max.x) * 0.5f;

    // Desk: top slab, 4 legs, and a back panel.
    glColor3f(0.42f, 0.30f, 0.20f);
    drawBox({ b.min.x, topY, b.min.z }, { b.max.x, b.max.y, b.max.z });
    glColor3f(0.20f, 0.21f, 0.24f);
    const float leg = 0.06f;
    drawBox({ b.min.x, 0, b.min.z }, { b.min.x + leg, topY, b.min.z + leg });
    drawBox({ b.max.x - leg, 0, b.min.z }, { b.max.x, topY, b.min.z + leg });
    drawBox({ b.min.x, 0, b.max.z - leg }, { b.min.x + leg, topY, b.max.z });
    drawBox({ b.max.x - leg, 0, b.max.z - leg }, { b.max.x, topY, b.max.z });
    drawBox({ b.min.x + leg, 0.25f, b.min.z }, { b.max.x - leg, topY, b.min.z + 0.03f });

    // Monitor facing +Z (into the room), near the wall.
    const float top = b.max.y;
    const float mz = b.min.z + 0.3f;
    glColor3f(0.10f, 0.10f, 0.12f);
    boxAt(cx, top + 0.01f, mz, 0.28f, 0.02f, 0.18f);         // foot
    boxAt(cx, top + 0.10f, mz, 0.05f, 0.18f, 0.05f);         // neck
    boxAt(cx, top + 0.38f, mz, 0.66f, 0.40f, 0.04f);         // bezel
    boxAt(cx + 0.1f, top + 0.03f, mz + 0.38f, 0.40f, 0.03f, 0.14f);   // keyboard

    // Screen: glowing panel on the front of the bezel with a few "text" lines.
    beginEmissive();
    glColor3f(0.08f, 0.35f, 0.42f);
    boxAt(cx, top + 0.38f, mz + 0.021f, 0.58f, 0.32f, 0.004f);
    float blink = (std::fmod(time, 1.0f) < 0.5f) ? 1.0f : 0.4f;
    glColor3f(0.3f * blink, 0.9f * blink, 0.6f * blink);
    for (int i = 0; i < 4; ++i)
        boxAt(cx - 0.08f, top + 0.50f - 0.07f * i, mz + 0.024f, 0.36f - 0.06f * (i & 1), 0.02f, 0.004f);
    endEmissive();
}

static void drawCrate(const Box& b) {
    const float t = 0.04f;                                   // thickness of the dark edge frame
    glColor3f(0.45f, 0.32f, 0.17f);                          // wood
    drawBox(b.min, b.max);
    glColor3f(0.28f, 0.19f, 0.10f);                          // darker corner posts and top/bottom bands
    const Vec3 lo = b.min - Vec3{ 0.01f, 0.0f, 0.01f };
    const Vec3 hi = b.max + Vec3{ 0.01f, 0.0f, 0.01f };
    drawBox({ lo.x, lo.y, lo.z }, { lo.x + t, hi.y, lo.z + t });
    drawBox({ hi.x - t, lo.y, lo.z }, { hi.x, hi.y, lo.z + t });
    drawBox({ lo.x, lo.y, hi.z - t }, { lo.x + t, hi.y, hi.z });
    drawBox({ hi.x - t, lo.y, hi.z - t }, { hi.x, hi.y, hi.z });
    drawBox({ lo.x, hi.y - t, lo.z }, { hi.x, hi.y, hi.z });            // top band
    drawBox({ lo.x, lo.y, lo.z }, { hi.x, lo.y + t, hi.z });            // bottom band
}

// Warning beacon: base, dome and a dark paddle that spins around the lamp.
// Red while the level is unsolved, green once solved.
static void drawBeacon(float x, float y, float z, bool solved, float time) {
    glColor3f(0.15f, 0.15f, 0.17f);
    pipeAlongY(x, y, z, 0.06f, 0.09f);

    beginEmissive();
    if (solved) glColor3f(0.2f, 0.95f, 0.3f);
    else {
        float p = 0.7f + 0.3f * std::sin(time * 6.0f);
        glColor3f(p, 0.05f, 0.05f);
    }
    glPushMatrix();
    glTranslatef(x, y + 0.06f, z);
    drawDome(0.075f, 16, 6);
    glPopMatrix();
    endEmissive();

    // Spinning paddle (object hierarchy: translate to the lamp, then rotate, then offset the box).
    glPushMatrix();
    glTranslatef(x, y + 0.10f, z);
    glRotatef(time * 240.0f, 0, 1, 0);
    glColor3f(0.08f, 0.08f, 0.09f);
    boxAt(0.085f, 0.0f, 0.0f, 0.04f, 0.07f, 0.09f);
    glPopMatrix();
}

// Text on a surface in the 3D world, drawn with the same bitmap font as the HUD (stb_easy_font gives
// quads in "pixels", y downward). Meant for a wall facing NORTH (-Z, towards a viewer who looks south):
// the text is centred at (cx, cy, cz), `k` = metres per font pixel. Call it while lighting is off.
static void drawWorldTextNorth(const char* text, float cx, float cy, float cz, float k) {
    static char buffer[4000];
    int quads = stb_easy_font_print(0, 0, (char*)text, nullptr, buffer, sizeof(buffer));
    float width = (float)stb_easy_font_width((char*)text);
    glPushMatrix();
    glTranslatef(cx, cy, cz);
    glRotatef(180.0f, 0, 1, 0);              // local +X now points to world -X = the RIGHT of a viewer facing south
    glScalef(k, -k, 1.0f);                   // pixels -> metres, and flip y (the font's y grows downward)
    glTranslatef(-width * 0.5f, -4.0f, 0.0f);   // centre the text (about 8 pixels tall)
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, buffer);
    glDrawArrays(GL_QUADS, 0, quads * 4);
    glDisableClientState(GL_VERTEX_ARRAY);
    glPopMatrix();
}

// Console with a status screen: red "NO POWER" until the level is solved, then green "POWER ON";
// a warning beacon on top. Used on both levels (it faces -Z, towards the room).
static void drawControlPanel(const Box& b, bool solved, float time) {
    const float cx = (b.min.x + b.max.x) * 0.5f;

    // Console body, with a slightly wider top.
    glColor3f(0.24f, 0.27f, 0.31f);
    drawBox(b.min, b.max);
    glColor3f(0.14f, 0.15f, 0.18f);
    drawBox({ b.min.x - 0.02f, b.max.y, b.min.z - 0.02f }, { b.max.x + 0.02f, b.max.y + 0.04f, b.max.z });

    const float fz = b.min.z - 0.012f;
    beginEmissive();

    // The screen: dark glass with a frame of light, and the status text in the middle.
    glColor3f(0.02f, 0.03f, 0.03f);
    boxAt(cx, 1.12f, fz + 0.006f, 0.90f, 0.28f, 0.008f);
    if (solved) glColor3f(0.2f, 0.95f, 0.3f);
    else        glColor3f(0.55f + 0.45f * std::sin(time * 3.0f), 0.06f, 0.06f);   // pulsing red
    drawWorldTextNorth(solved ? "POWER ON" : "NO POWER", cx, 1.12f, fz - 0.002f, 0.0135f);

    // Buttons and indicator lights below the screen.
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 4; ++col) {
            bool on = ((row * 4 + col) % 3 == 0);
            float px = cx - 0.36f + col * 0.24f;
            float py = 0.62f + row * 0.18f;
            if (solved)  glColor3f(0.1f, on ? 0.9f : 0.4f, 0.2f);
            else         glColor3f(on ? 0.9f : 0.35f, on ? 0.15f : 0.08f, 0.1f);
            boxAt(px, py, fz, 0.10f, 0.08f, 0.024f);
        }
    }
    endEmissive();

    drawBeacon(cx, b.max.y + 0.04f, (b.min.z + b.max.z) * 0.5f, solved, time);
}

// ------------------------------------------------------------------ Level 2: the network lab
// One server rack. It faces -X (towards the room). ledMode: 0 = every LED blinks in its own rhythm
// (green, amber or blue), 1 = all LEDs flash green together (a case was just cleared),
// 2 = all LEDs stay green (the level is solved).
static void drawServerRack(const Box& b, int ledMode, float time, int index) {
    const float fx = b.min.x;                                   // the front face
    const float width = b.max.z - b.min.z;

    glColor3f(0.10f, 0.11f, 0.13f);
    drawBox(b.min, b.max);                                      // body
    glColor3f(0.17f, 0.18f, 0.21f);                             // front frame: two posts and a top plate
    drawBox({ fx - 0.02f, 0.0f, b.min.z },          { fx + 0.02f, b.max.y, b.min.z + 0.03f });
    drawBox({ fx - 0.02f, 0.0f, b.max.z - 0.03f },  { fx + 0.02f, b.max.y, b.max.z });
    drawBox({ fx - 0.02f, b.max.y - 0.04f, b.min.z }, { b.max.x, b.max.y, b.max.z });

    // Nine equipment units (servers and switches), alternating shades.
    for (int row = 0; row < 9; ++row) {
        float y0 = 0.12f + row * 0.2f;
        if (row & 1) glColor3f(0.22f, 0.23f, 0.27f); else glColor3f(0.17f, 0.18f, 0.21f);
        drawBox({ fx - 0.014f, y0, b.min.z + 0.04f }, { fx + 0.01f, y0 + 0.16f, b.max.z - 0.04f });
    }

    // The LEDs: 4 per unit, small emissive blocks on the front.
    beginEmissive();
    for (int row = 0; row < 9; ++row) {
        for (int col = 0; col < 4; ++col) {
            unsigned int id = (unsigned int)(index * 100 + row * 4 + col);
            float phase = hash01(id) * 6.2832f;
            float freq  = 1.5f + hash01(id + 7u) * 5.0f;                      // each LED blinks at its own speed
            float on    = (std::sin(time * freq + phase) > 0.15f) ? 1.0f : 0.2f;
            float r, g, bl;
            if (ledMode == 2) {                                               // solved: calm steady green
                r = 0.10f; g = 0.95f; bl = 0.25f; on = 1.0f;
            } else if (ledMode == 1) {                                        // case cleared: all flash green together
                r = 0.10f; g = 0.95f; bl = 0.25f; on = (std::fmod(time * 5.0f, 1.0f) < 0.5f) ? 1.0f : 0.15f;
            } else {
                float pick = hash01(id + 13u);                                // mostly green, some amber, a few blue
                if      (pick < 0.60f) { r = 0.10f; g = 0.90f; bl = 0.20f; }
                else if (pick < 0.85f) { r = 1.00f; g = 0.60f; bl = 0.10f; }
                else                   { r = 0.20f; g = 0.50f; bl = 1.00f; }
            }
            glColor3f(r * on, g * on, bl * on);
            float z = b.min.z + 0.12f + col * (width - 0.24f) / 3.0f;
            boxAt(fx - 0.020f, 0.12f + row * 0.2f + 0.08f, z, 0.012f, 0.025f, 0.025f);
        }
    }
    endEmissive();
}

// A computer monitor standing at (x, y, z) with its screen turned to face the direction given by yawDeg
// (0 = looks towards +Z, 90 = towards +X). The text lines blink a little.
static void drawMonitorAt(float x, float y, float z, float yawDeg, float time, float phase) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(yawDeg, 0, 1, 0);
    glColor3f(0.10f, 0.10f, 0.12f);
    boxAt(0.0f, 0.01f, 0.0f, 0.28f, 0.02f, 0.18f);           // foot
    boxAt(0.0f, 0.10f, 0.0f, 0.05f, 0.18f, 0.05f);           // neck
    boxAt(0.0f, 0.38f, 0.0f, 0.66f, 0.40f, 0.04f);           // bezel
    beginEmissive();
    glColor3f(0.06f, 0.30f, 0.38f);
    boxAt(0.0f, 0.38f, 0.021f, 0.58f, 0.32f, 0.004f);        // screen
    float blink = (std::sin(time * 2.0f + phase) > 0.0f) ? 1.0f : 0.5f;
    glColor3f(0.3f * blink, 0.9f * blink, 0.6f * blink);
    for (int i = 0; i < 4; ++i)
        boxAt(-0.08f, 0.50f - 0.07f * i, 0.024f, 0.36f - 0.06f * (i & 1), 0.02f, 0.004f);
    endEmissive();
    glPopMatrix();
}

// Workbench along the west wall: three monitors facing east, keyboards, an oscilloscope and a cable reel.
static void drawWorkbench(const Box& b, float time) {
    const float topY = 0.84f;
    const float len = b.max.z - b.min.z;
    const float cx = (b.min.x + b.max.x) * 0.5f;

    glColor3f(0.30f, 0.32f, 0.36f);
    drawBox({ b.min.x, topY, b.min.z }, { b.max.x, b.max.y, b.max.z });                 // top
    glColor3f(0.14f, 0.15f, 0.18f);
    const float leg = 0.06f;
    drawBox({ b.min.x, 0, b.min.z }, { b.min.x + leg, topY, b.min.z + leg });            // legs
    drawBox({ b.max.x - leg, 0, b.min.z }, { b.max.x, topY, b.min.z + leg });
    drawBox({ b.min.x, 0, b.max.z - leg }, { b.min.x + leg, topY, b.max.z });
    drawBox({ b.max.x - leg, 0, b.max.z - leg }, { b.max.x, topY, b.max.z });
    drawBox({ b.min.x + leg, 0.25f, b.min.z + leg }, { b.max.x - leg, 0.30f, b.max.z - leg });   // lower shelf

    for (int i = 0; i < 3; ++i) {
        float z = b.min.z + len * (i + 0.5f) / 3.0f;
        drawMonitorAt(b.min.x + 0.22f, b.max.y, z, 90.0f, time, i * 1.7f);              // facing +X, into the room
        glColor3f(0.10f, 0.10f, 0.12f);
        boxAt(cx + 0.12f, b.max.y + 0.015f, z, 0.14f, 0.03f, 0.40f);                     // keyboard
    }
    // Oscilloscope at the south end of the bench: a box with a glowing green trace.
    const float oz = b.max.z - 0.22f;
    glColor3f(0.22f, 0.24f, 0.28f);
    boxAt(cx + 0.05f, b.max.y + 0.11f, oz, 0.30f, 0.22f, 0.28f);
    beginEmissive();
    glColor3f(0.1f, 0.9f, 0.3f);
    boxAt(cx - 0.101f, b.max.y + 0.13f, oz, 0.004f, 0.10f, 0.20f);
    glColor3f(0.4f, 1.0f, 0.5f);
    for (int i = 0; i < 6; ++i)
        boxAt(cx - 0.104f, b.max.y + 0.13f + 0.03f * std::sin(time * 3.0f + i * 1.2f), oz - 0.08f + 0.03f * i, 0.003f, 0.012f, 0.025f);
    endEmissive();
    // A reel of blue cable on the shelf below.
    glColor3f(0.15f, 0.30f, 0.70f);
    pipeAlongX(cx - 0.1f, 0.30f, b.min.z + 0.5f, 0.25f, 0.12f);
}

// Long optical table in the south-east: a thick steel top with a grid of tiny holes, a few optical
// posts with mirror mounts, and a small laser head. Nothing on it is near the beams.
static void drawOpticalTable(const Box& b, float time) {
    const float topY = 0.78f;
    // Pneumatic legs and a frame under the top.
    glColor3f(0.16f, 0.17f, 0.20f);
    const float inset = 0.15f;
    const float xs[2] = { b.min.x + inset, b.max.x - inset }, zs[2] = { b.min.z + inset, b.max.z - inset };
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j) {
            glPushMatrix();
            glTranslatef(xs[i], 0.0f, zs[j]);
            drawCylinder(0.07f, topY - 0.17f, 12);
            glPopMatrix();
        }
    drawBox({ b.min.x + 0.1f, topY - 0.17f, b.min.z + 0.1f }, { b.max.x - 0.1f, topY, b.max.z - 0.1f });
    glColor3f(0.58f, 0.61f, 0.65f);
    drawBox({ b.min.x, topY, b.min.z }, { b.max.x, b.max.y, b.max.z });                  // the steel top

    // The hole grid (every 10 cm): one batch of tiny dark squares.
    glColor3f(0.08f, 0.09f, 0.10f);
    glNormal3f(0, 1, 0);
    glBegin(GL_QUADS);
    const float h = 0.009f, y = b.max.y + 0.0008f;
    for (float x = b.min.x + 0.1f; x < b.max.x - 0.05f; x += 0.1f)
        for (float z = b.min.z + 0.1f; z < b.max.z - 0.05f; z += 0.1f) {
            glVertex3f(x - h, y, z + h); glVertex3f(x + h, y, z + h);
            glVertex3f(x + h, y, z - h); glVertex3f(x - h, y, z - h);
        }
    glEnd();

    // Optical posts with small mirror mounts (decoration), at a few grid points.
    const float px[4] = { 2.8f, 3.2f, 3.8f, 4.3f }, pz[4] = { 3.9f, 4.2f, 3.8f, 4.1f }, yaw[4] = { 30.0f, -60.0f, 100.0f, 10.0f };
    for (int i = 0; i < 4; ++i) {
        glColor3f(0.30f, 0.32f, 0.36f);
        glPushMatrix();
        glTranslatef(px[i], b.max.y, pz[i]);
        drawCylinder(0.012f, 0.14f, 8);
        glTranslatef(0.0f, 0.14f, 0.0f);
        glRotatef(yaw[i], 0, 1, 0);
        glColor3f(0.65f, 0.85f, 0.95f);
        boxAt(0.0f, 0.0f, 0.0f, 0.05f, 0.05f, 0.008f);       // a tiny mirror
        glPopMatrix();
    }
    // Laser head at the west end, with a small red lens that glows.
    glColor3f(0.30f, 0.10f, 0.10f);
    boxAt(b.min.x + 0.3f, b.max.y + 0.05f, b.min.z + 0.45f, 0.20f, 0.10f, 0.10f);
    beginEmissive();
    float glow = 0.6f + 0.4f * std::sin(time * 5.0f);
    glColor3f(glow, 0.05f, 0.05f);
    boxAt(b.min.x + 0.405f, b.max.y + 0.05f, b.min.z + 0.45f, 0.012f, 0.025f, 0.025f);
    endEmissive();
}

// Open cable trays under the ceiling, rods that hold them, and cables that hang down.
// Everything is above y = 2.5, far above the beam (y = 1.2).
static void trayAlongZ(float x, float z0, float z1, float y, float ceil) {
    glColor3f(0.25f, 0.27f, 0.30f);
    drawBox({ x - 0.15f, y, z0 }, { x + 0.15f, y + 0.02f, z1 });                          // base
    drawBox({ x - 0.15f, y + 0.02f, z0 }, { x - 0.135f, y + 0.08f, z1 });                 // sides
    drawBox({ x + 0.135f, y + 0.02f, z0 }, { x + 0.15f, y + 0.08f, z1 });
    glColor3f(0.15f, 0.16f, 0.18f);
    for (float z = z0 + 0.3f; z < z1; z += 1.6f) pipeAlongY(x, y + 0.08f, z, ceil - y - 0.08f, 0.012f);   // hanger rods
}
static void trayAlongX(float z, float x0, float x1, float y, float ceil) {
    glColor3f(0.25f, 0.27f, 0.30f);
    drawBox({ x0, y, z - 0.15f }, { x1, y + 0.02f, z + 0.15f });
    drawBox({ x0, y + 0.02f, z - 0.15f }, { x1, y + 0.08f, z - 0.135f });
    drawBox({ x0, y + 0.02f, z + 0.135f }, { x1, y + 0.08f, z + 0.15f });
    glColor3f(0.15f, 0.16f, 0.18f);
    for (float x = x0 + 0.3f; x < x1; x += 1.6f) pipeAlongY(x, y + 0.08f, z, ceil - y - 0.08f, 0.012f);
}

static void drawNetworkCeiling(const Level& level) {
    const float ceil = level.room.bounds.max.y;
    const float y = 2.70f;
    trayAlongZ(4.45f, -3.2f, 2.0f, y, ceil);                  // above the rack row
    trayAlongX(-4.6f, -4.8f, 4.45f, y, ceil);                 // along the north wall
    trayAlongX( 2.1f, -4.6f, 4.45f, y, ceil);                 // across the room, above the walking aisle

    // Thick cables drop from the east tray into the top of each rack (racks are 2.1 m tall).
    const float colours[3][3] = { { 0.15f, 0.30f, 0.70f }, { 0.80f, 0.70f, 0.15f }, { 0.20f, 0.20f, 0.22f } };
    for (const Prop& p : level.props) {
        if (p.kind != PropKind::ServerRack) continue;
        float zc = (p.box.min.z + p.box.max.z) * 0.5f;
        for (int k = 0; k < 3; ++k) {
            glColor3f(colours[k][0], colours[k][1], colours[k][2]);
            pipeAlongY(4.40f + 0.05f * k, p.box.max.y, zc - 0.12f + 0.12f * k, y - p.box.max.y, 0.017f);
        }
    }
    // Loops of cable hanging from the cross tray (they end at about 2.5 m).
    for (int i = 0; i < 10; ++i) {
        float x = -4.0f + i * 0.85f;
        float drop = 0.12f + 0.08f * (float)(i % 3);
        glColor3f(colours[i % 3][0], colours[i % 3][1], colours[i % 3][2]);
        pipeAlongY(x, y - drop, 2.1f - 0.05f * (i % 2), drop, 0.014f);
    }
}

static void drawPipes(const Room& room) {
    const Vec3 a = room.bounds.min, b = room.bounds.max;
    const float o = 0.12f;                                   // how far pipes sit in front of the wall

    // Grey-blue pipes along the north and east walls, a yellow gas pipe on the west wall.
    glColor3f(0.36f, 0.42f, 0.48f);
    pipeAlongX(a.x + 0.1f, 2.50f, a.z + o, b.x - a.x - 0.2f, 0.08f);
    pipeAlongX(a.x + 0.1f, 2.20f, a.z + o, b.x - a.x - 0.2f, 0.05f);
    pipeAlongZ(b.x - o, 2.55f, a.z + 0.1f, b.z - a.z - 0.2f, 0.07f);
    pipeAlongY(a.x + o, a.y, a.z + o, b.y - a.y, 0.07f);     // vertical pipe, north-west corner
    pipeAlongY(b.x - o, a.y, a.z + o, b.y - a.y, 0.07f);     // vertical pipe, north-east corner

    glColor3f(0.78f, 0.66f, 0.12f);
    pipeAlongZ(a.x + o, 2.40f, a.z + 0.1f, b.z - a.z - 0.2f, 0.06f);

    // Brackets that hold the north pipes to the wall.
    glColor3f(0.15f, 0.16f, 0.18f);
    for (float x = a.x + 1.0f; x < b.x; x += 2.5f)
        boxAt(x, 2.35f, a.z + 0.05f, 0.08f, 0.5f, 0.1f);
}

// Ceiling fan: a small object hierarchy. Rod and motor hang from the ceiling;
// the hub and 4 blades turn together about the vertical axis.
static void drawCeilingFan(const Room& room, float time) {
    const float fx = -1.5f, fz = 0.0f;                       // clear of the lamp at the ceiling centre
    const float ceil = room.bounds.max.y;

    glColor3f(0.15f, 0.15f, 0.17f);
    pipeAlongY(fx, ceil - 0.25f, fz, 0.25f, 0.02f);          // rod
    pipeAlongY(fx, ceil - 0.37f, fz, 0.12f, 0.11f);          // motor housing

    glPushMatrix();
    glTranslatef(fx, ceil - 0.37f, fz);                      // 1) go to the motor
    glRotatef(time * 220.0f, 0, 1, 0);                       // 2) everything below spins with the motor
    glColor3f(0.10f, 0.10f, 0.12f);
    pipeAlongY(0.0f, -0.04f, 0.0f, 0.04f, 0.09f);            // hub
    glColor3f(0.40f, 0.28f, 0.16f);
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glRotatef(90.0f * i, 0, 1, 0);                       // 3) point blade i in its own direction
        glTranslatef(0.40f, -0.03f, 0.0f);                   // 4) move it out from the hub
        glRotatef(12.0f, 1, 0, 0);                           // 5) tilt (pitch) the blade like a real fan
        boxAt(0.0f, 0.0f, 0.0f, 0.62f, 0.015f, 0.16f);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawLabProps(const Level& level, bool solved, float time, int ledMode) {
    int rackIndex = 0;
    for (const Prop& p : level.props) {
        switch (p.kind) {
            case PropKind::Desk:         drawDesk(p.box, time);               break;
            case PropKind::Crate:        drawCrate(p.box);                    break;
            case PropKind::ControlPanel: drawControlPanel(p.box, solved, time); break;
            case PropKind::TurretBase:   break;          // drawn together with the turret (drawTurret)
            case PropKind::Terminal:     break;          // drawn by drawTerminals (it needs the laser state)
            case PropKind::ServerRack:   drawServerRack(p.box, ledMode, time, rackIndex++); break;
            case PropKind::Workbench:    drawWorkbench(p.box, time);          break;
            case PropKind::OpticalTable: drawOpticalTable(p.box, time);       break;
        }
    }
    if (level.networkLab) drawNetworkCeiling(level);       // Level 2: cable trays instead of pipes
    else                  drawPipes(level.room);
    drawCeilingFan(level.room, time);

    // Exit markers inside the alcove (hidden behind the door until it opens):
    // a glowing green strip on the floor and a sign on the end wall.
    const Box& z = level.exitZone;
    beginEmissive();
    glColor3f(0.1f, 0.8f, 0.3f);
    drawBox({ z.min.x, 0.0f, z.min.z }, { z.max.x, 0.01f, z.max.z });
    boxAt((z.min.x + z.max.x) * 0.5f, 2.1f, level.room.bounds.max.z - 0.02f, 0.9f, 0.18f, 0.03f);
    endEmissive();
}
