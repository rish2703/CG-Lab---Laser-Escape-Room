// laser_render.cpp - the beam as camera-facing quads ("billboards") with additive blending.
//
// Why not GL_LINES with glLineWidth? Wide lines are unreliable in legacy OpenGL.
// A quad that always turns its flat side towards the camera looks like a thick
// glowing line from every angle.
#include "gfx/laser_render.h"
#include "gfx/gl.h"
#include "core/effects.h"
#include <cmath>

// One beam segment a..b as a quad of total width 2*halfWidth, facing the camera.
static void beamQuad(Vec3 a, Vec3 b, Vec3 eye, float halfWidth) {
    Vec3 mid   = (a + b) * 0.5f;
    Vec3 dir   = normalize(b - a);                  // along the beam
    Vec3 toCam = normalize(eye - mid);              // from the beam to the camera
    // The sideways direction is perpendicular to BOTH the beam and the view
    // direction, so the quad's flat side faces the camera.
    Vec3 side  = cross(dir, toCam);
    // Looking straight along the beam makes `side` almost zero: use any perpendicular instead.
    side = (length(side) < 1e-3f) ? Vec3{ 0, 1, 0 } : normalize(side);
    side = side * halfWidth;

    Vec3 p0 = a + side, p1 = a - side, p2 = b - side, p3 = b + side;
    glBegin(GL_QUADS);
    glVertex3f(p0.x, p0.y, p0.z);
    glVertex3f(p1.x, p1.y, p1.z);
    glVertex3f(p2.x, p2.y, p2.z);
    glVertex3f(p3.x, p3.y, p3.z);
    glEnd();
}

// A soft round glow facing the camera: bright in the middle, fading to nothing
// at the rim (a triangle fan whose centre vertex is opaque and rim vertices are transparent).
static void glowSpot(Vec3 c, float radius, Vec3 eye, float r, float g, float b, float alpha) {
    Vec3 toCam = normalize(eye - c);
    Vec3 right = cross(Vec3{ 0, 1, 0 }, toCam);
    right = (length(right) < 1e-3f) ? Vec3{ 1, 0, 0 } : normalize(right);
    Vec3 up = cross(toCam, right);

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(r, g, b, alpha);
    glVertex3f(c.x, c.y, c.z);
    glColor4f(r, g, b, 0.0f);
    const int N = 20;
    for (int i = 0; i <= N; ++i) {
        float a = 2.0f * PI * i / N;
        Vec3 p = c + right * (radius * std::cos(a)) + up * (radius * std::sin(a));
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
}

void drawLaser(const Emitter& emitter,
               const std::vector<LaserSegment>& traced,
               const std::vector<MirrorHit>& hits,
               bool sensorHit, Vec3 sensorPos, Vec3 eye, float time) {
    if (traced.empty()) return;

    // The trace ends at the edge of the sensor's hit circle. For drawing, let the beam
    // run on to the sensor face (the closest point on the beam line to the sensor centre).
    std::vector<LaserSegment> segments = traced;
    if (sensorHit) {
        LaserSegment& last = segments.back();
        Vec3 dir = normalize(last.b - last.a);
        float reach = dot(sensorPos - last.a, dir);
        if (reach > length(last.b - last.a)) last.b = last.a + dir * reach;
    }

    // Save the state we change. The depth TEST stays on, so walls and the pillar hide
    // the beam; depth WRITES are off, so beam quads do not hide each other.
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);              // additive: result = source * alpha + what is already there
    glDepthMask(GL_FALSE);

    float pulse = 0.85f + 0.15f * std::sin(time * 8.0f);     // gentle flicker

    // Pass 1: wide, faint glow around the beam.
    glColor4f(1.0f, 0.15f, 0.15f, 0.25f * pulse);
    for (const LaserSegment& s : segments) beamQuad(s.a, s.b, eye, 0.06f);

    // Pass 2: thin, bright core.
    glColor4f(1.0f, 0.25f, 0.25f, pulse);
    for (const LaserSegment& s : segments) beamQuad(s.a, s.b, eye, 0.012f);

    // Glow at the emitter lens (the lens sits 0.1 m in front of the emitter position).
    Vec3 lens = emitter.pos + emitter.dir * 0.11f;
    glowSpot(lens, 0.16f, eye, 1.0f, 0.3f, 0.25f, 0.8f * pulse);

    // Glow where the beam touches each mirror.
    for (const MirrorHit& h : hits)
        glowSpot(h.point, 0.22f, eye, 1.0f, 0.55f, 0.45f, 0.9f * pulse);

    // Glow at the end of the beam: big and green-white on the sensor, small and red on a wall.
    Vec3 end = segments.back().b;
    if (sensorHit) glowSpot(end, 0.45f, eye, 0.5f, 1.0f, 0.6f, 1.0f * pulse);
    else           glowSpot(end, 0.12f, eye, 1.0f, 0.35f, 0.3f, 0.7f * pulse);

    // Sparks: small glowing dots that fly off every mirror hit (warm white). Each spark is a
    // pure function of time (see core/effects.h), so nothing is stored between frames.
    for (const MirrorHit& h : hits)
        for (int k = 0; k < SPARKS_PER_HIT; ++k) {
            Spark s = sparkAt(h.point, h.normal, h.mirror, k, time);   // seed = mirror index: stable when the beam changes
            glowSpot(s.pos, s.radius, eye, 1.0f, 0.8f, 0.5f, s.alpha);
        }
    // ...and a green shower from the sensor face while the beam touches it.
    if (sensorHit) {
        Vec3 back = normalize(segments.back().a - segments.back().b);   // pointing back towards the beam source
        for (int k = 0; k < SPARKS_PER_HIT; ++k) {
            Spark s = sparkAt(end, back, 100, k, time);
            glowSpot(s.pos, s.radius * 1.3f, eye, 0.5f, 1.0f, 0.6f, s.alpha);
        }
    }

    glPopAttrib();
}
