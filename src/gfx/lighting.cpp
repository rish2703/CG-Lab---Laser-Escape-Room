// lighting.cpp - flashlight, room light and ambient. See lighting.h.
#include "gfx/lighting.h"
#include "gfx/gl.h"

void lightingInit() {
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);          // keep normals unit length (needed for correct brightness)
    glEnable(GL_COLOR_MATERIAL);     // glColor() also sets the material colour
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Very dim global ambient light: the room is nearly dark without the flashlight.
    GLfloat ambient[4] = { 0.05f, 0.06f, 0.09f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);

    // ---- Flashlight (LIGHT0): warm white spotlight --------------------------------
    GLfloat warm[4]  = { 1.0f, 0.95f, 0.8f, 1.0f };
    GLfloat none[4]  = { 0.0f, 0.0f, 0.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_DIFFUSE, warm);
    glLightfv(GL_LIGHT0, GL_AMBIENT, none);              // no ambient contribution: only the cone lights things
    glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, 22.0f);          // half-angle of the cone, in degrees
    glLightf(GL_LIGHT0, GL_SPOT_EXPONENT, 12.0f);        // higher = tighter, brighter centre, soft edge
    // Attenuation: intensity is divided by (constant + linear*d + quadratic*d^2),
    // so the light fades with distance d from the lamp.
    glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.05f);
    glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.02f);

    // ---- Room light (LIGHT1): positional white light, off until the level is solved ----
    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 180.0f);         // 180 = not a spotlight, shines in all directions
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.02f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.005f);
    glDisable(GL_LIGHT1);
}

void lightingUpdate(Vec3 eye, Vec3 forward, bool flashlightOn, float roomLight, float flashlightPower) {
    // ---- Flashlight: set position/direction NOW, while only the view matrix is active ----
    if (flashlightOn && flashlightPower > 0.0f) {
        glEnable(GL_LIGHT0);
        GLfloat pos[4] = { eye.x, eye.y, eye.z, 1.0f };            // w = 1: a lamp at a point
        GLfloat dir[3] = { forward.x, forward.y, forward.z };
        glLightfv(GL_LIGHT0, GL_POSITION, pos);
        glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, dir);
        GLfloat p = flashlightPower;
        GLfloat diffuse[4] = { 1.0f * p, 0.95f * p, 0.8f * p, 1.0f };
        glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    } else {
        glDisable(GL_LIGHT0);
    }

    // ---- Room light: fixed in the world at the ceiling centre, brightness 0..1 ----
    if (roomLight > 0.001f) {
        glEnable(GL_LIGHT1);
        GLfloat pos[4] = { 0.0f, 2.8f, 0.0f, 1.0f };
        glLightfv(GL_LIGHT1, GL_POSITION, pos);
        GLfloat r = roomLight;
        GLfloat diffuse[4] = { 1.0f * r, 1.0f * r, 0.95f * r, 1.0f };
        GLfloat ambient[4] = { 0.25f * r, 0.25f * r, 0.25f * r, 1.0f };   // lifts the whole room, not just near the lamp
        glLightfv(GL_LIGHT1, GL_DIFFUSE, diffuse);
        glLightfv(GL_LIGHT1, GL_AMBIENT, ambient);
    } else {
        glDisable(GL_LIGHT1);
    }
}
