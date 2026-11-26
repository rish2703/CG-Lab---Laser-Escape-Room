// debug_draw.cpp - F4 debug drawing. See debug_draw.h.
#include "gfx/debug_draw.h"
#include "gfx/gl.h"
#include <cmath>

static void line(Vec3 a, Vec3 b) {
    glVertex3f(a.x, a.y, a.z);
    glVertex3f(b.x, b.y, b.z);
}

// The 12 edges of a box.
static void wireBox(const Box& b) {
    Vec3 lo = b.min, hi = b.max;
    glBegin(GL_LINES);
    for (int i = 0; i < 2; ++i) {                    // bottom (y = lo) then top (y = hi)
        float y = i == 0 ? lo.y : hi.y;
        line({ lo.x, y, lo.z }, { hi.x, y, lo.z });
        line({ hi.x, y, lo.z }, { hi.x, y, hi.z });
        line({ hi.x, y, hi.z }, { lo.x, y, hi.z });
        line({ lo.x, y, hi.z }, { lo.x, y, lo.z });
    }
    line({ lo.x, lo.y, lo.z }, { lo.x, hi.y, lo.z });  // 4 vertical edges
    line({ hi.x, lo.y, lo.z }, { hi.x, hi.y, lo.z });
    line({ hi.x, lo.y, hi.z }, { hi.x, hi.y, hi.z });
    line({ lo.x, lo.y, hi.z }, { lo.x, hi.y, hi.z });
    glEnd();
}

static void cross3(Vec3 p, float s) {                // small 3D cross marker
    glBegin(GL_LINES);
    line({ p.x - s, p.y, p.z }, { p.x + s, p.y, p.z });
    line({ p.x, p.y - s, p.z }, { p.x, p.y + s, p.z });
    line({ p.x, p.y, p.z - s }, { p.x, p.y, p.z + s });
    glEnd();
}

void drawDebug(const Level& level,
               const std::vector<Mirror>& mirrors,
               const std::vector<LaserSegment>& segments,
               const std::vector<MirrorHit>& hits,
               float doorOpenAmount) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);                        // draw over everything so nothing is hidden
    glLineWidth(1.0f);

    // Collision boxes (what the player cannot walk through).
    glColor3f(0.2f, 0.8f, 1.0f);
    for (const Box& b : playerBlockers(level, mirrors, doorOpenAmount)) wireBox(b);

    // Mirror normals: from the glass centre, 0.7 m along n = (sin yaw, 0, cos yaw).
    glColor3f(1.0f, 0.9f, 0.1f);
    glBegin(GL_LINES);
    for (const Mirror& m : mirrors) {
        Vec2 n = mirrorNormalXZ(m.yawDeg);
        line(m.pos, m.pos + Vec3{ n.x * 0.7f, 0.0f, n.y * 0.7f });
    }
    glEnd();

    // The beam as the maths computed it.
    glColor3f(0.2f, 1.0f, 0.2f);
    glBegin(GL_LINES);
    for (const LaserSegment& s : segments) line(s.a, s.b);
    glEnd();

    // Hit points: the end of every segment (bounce points, wall or sensor).
    glColor3f(1.0f, 0.2f, 0.2f);
    for (const LaserSegment& s : segments) cross3(s.b, 0.1f);
    for (const MirrorHit& h : hits) cross3(h.point, 0.15f);

    glPopAttrib();
}
