// draw.cpp - basic shapes with correct normals. See draw.h.
#include "gfx/draw.h"
#include "gfx/gl.h"
#include <cmath>

static void vertex(Vec3 p) { glVertex3f(p.x, p.y, p.z); }

void drawGridQuad(Vec3 origin, Vec3 u, Vec3 v, int nu, int nv, Vec3 normal) {
    if (nu < 1) nu = 1;
    if (nv < 1) nv = 1;
    Vec3 du = u * (1.0f / nu);           // size of one cell along u
    Vec3 dv = v * (1.0f / nv);           // size of one cell along v
    glNormal3f(normal.x, normal.y, normal.z);
    glBegin(GL_QUADS);
    for (int i = 0; i < nu; ++i) {
        for (int j = 0; j < nv; ++j) {
            Vec3 p = origin + du * (float)i + dv * (float)j;   // cell corner
            vertex(p);
            vertex(p + du);
            vertex(p + du + dv);
            vertex(p + dv);
        }
    }
    glEnd();
}

void drawBox(Vec3 a, Vec3 b) {
    // a = min corner, b = max corner. One quad per face, normal = face direction.
    glBegin(GL_QUADS);
    // +X (east)
    glNormal3f(1, 0, 0);
    glVertex3f(b.x, a.y, a.z); glVertex3f(b.x, b.y, a.z); glVertex3f(b.x, b.y, b.z); glVertex3f(b.x, a.y, b.z);
    // -X (west)
    glNormal3f(-1, 0, 0);
    glVertex3f(a.x, a.y, b.z); glVertex3f(a.x, b.y, b.z); glVertex3f(a.x, b.y, a.z); glVertex3f(a.x, a.y, a.z);
    // +Y (top)
    glNormal3f(0, 1, 0);
    glVertex3f(a.x, b.y, a.z); glVertex3f(a.x, b.y, b.z); glVertex3f(b.x, b.y, b.z); glVertex3f(b.x, b.y, a.z);
    // -Y (bottom)
    glNormal3f(0, -1, 0);
    glVertex3f(a.x, a.y, b.z); glVertex3f(a.x, a.y, a.z); glVertex3f(b.x, a.y, a.z); glVertex3f(b.x, a.y, b.z);
    // +Z (south)
    glNormal3f(0, 0, 1);
    glVertex3f(a.x, a.y, b.z); glVertex3f(b.x, a.y, b.z); glVertex3f(b.x, b.y, b.z); glVertex3f(a.x, b.y, b.z);
    // -Z (north)
    glNormal3f(0, 0, -1);
    glVertex3f(b.x, a.y, a.z); glVertex3f(a.x, a.y, a.z); glVertex3f(a.x, b.y, a.z); glVertex3f(b.x, b.y, a.z);
    glEnd();
}

void drawBoxCentered(Vec3 size) {
    Vec3 h = size * 0.5f;
    drawBox({ -h.x, -h.y, -h.z }, h);
}

void drawCylinder(float radius, float height, int slices, bool caps) {
    if (slices < 3) slices = 3;
    // Side: a strip of quads around the Y axis. The normal at angle a is the
    // direction from the axis to the surface: (cos a, 0, sin a). Giving each
    // vertex its own normal makes the side look smoothly round when lit.
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= slices; ++i) {
        float a = 2.0f * PI * i / slices;
        float c = std::cos(a), s = std::sin(a);
        glNormal3f(c, 0, s);
        glVertex3f(radius * c, 0.0f,   radius * s);   // bottom first, then top:
        glVertex3f(radius * c, height, radius * s);   // counter-clockwise seen from outside
    }
    glEnd();
    if (caps) {
        // Top cap at y = height facing +Y.
        glPushMatrix();
        glTranslatef(0, height, 0);
        drawDisc(radius, slices);
        glPopMatrix();
        // Bottom cap: the same disc turned upside down (rotate 180 about X).
        glPushMatrix();
        glRotatef(180.0f, 1, 0, 0);
        drawDisc(radius, slices);
        glPopMatrix();
    }
}

void drawDisc(float radius, int slices) {
    if (slices < 3) slices = 3;
    glNormal3f(0, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, 0, 0);                         // centre
    for (int i = slices; i >= 0; --i) {          // this order is counter-clockwise seen from above
        float a = 2.0f * PI * i / slices;
        glVertex3f(radius * std::cos(a), 0, radius * std::sin(a));
    }
    glEnd();
}

void drawRing(float innerRadius, float outerRadius, int slices) {
    if (slices < 3) slices = 3;
    glNormal3f(0, 1, 0);
    glBegin(GL_QUAD_STRIP);                       // one strip: inner/outer vertex pairs around the circle
    for (int i = slices; i >= 0; --i) {           // same winding as drawDisc (counter-clockwise from above)
        float a = 2.0f * PI * i / slices;
        float c = std::cos(a), s = std::sin(a);
        glVertex3f(innerRadius * c, 0, innerRadius * s);
        glVertex3f(outerRadius * c, 0, outerRadius * s);
    }
    glEnd();
}

void drawDome(float radius, int slices, int stacks) {
    if (slices < 3) slices = 3;
    if (stacks < 1) stacks = 1;
    // Latitude goes from 0 (the rim) to 90 degrees (the top). For a sphere the
    // surface normal at a point equals the direction from the centre to that
    // point, so normal = (cos lat cos a, sin lat, cos lat sin a).
    for (int j = 0; j < stacks; ++j) {
        float lat0 = 0.5f * PI * j / stacks;
        float lat1 = 0.5f * PI * (j + 1) / stacks;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= slices; ++i) {
            float a = 2.0f * PI * i / slices;
            float c = std::cos(a), s = std::sin(a);
            glNormal3f(std::cos(lat1) * c, std::sin(lat1), std::cos(lat1) * s);
            glVertex3f(radius * std::cos(lat1) * c, radius * std::sin(lat1), radius * std::cos(lat1) * s);
            glNormal3f(std::cos(lat0) * c, std::sin(lat0), std::cos(lat0) * s);
            glVertex3f(radius * std::cos(lat0) * c, radius * std::sin(lat0), radius * std::cos(lat0) * s);
        }
        glEnd();
    }
}
