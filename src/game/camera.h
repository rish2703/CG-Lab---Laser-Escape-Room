// camera.h - first-person camera (no OpenGL, so it can be unit tested).
// Conventions (PLAN.md section 8):
//   yaw   in radians, 0 = looking north (-Z), increasing yaw turns RIGHT (towards +X)
//   pitch in radians, positive looks up, clamped to +-85 degrees
#pragma once
#include "core/vec.h"

struct Camera {
    Vec3  pos { 0.0f, 1.6f, 0.0f };   // eye position (eye height 1.6 m)
    float yaw   = 0.0f;
    float pitch = 0.0f;

    float mouseSensitivity = 0.0022f; // radians per pixel of mouse movement
    float moveSpeed        = 3.0f;    // metres per second

    // Direction the camera looks (includes pitch).
    Vec3 forward() const;
    // Horizontal forward, used for W/S so looking up or down does not make you fly.
    Vec3 walkForward() const;
    // Horizontal right, used for A/D.
    Vec3 right() const;

    // Mouse look. dx, dy are the mouse movement in pixels since the last frame.
    void look(double dx, double dy);

    // Walk. forwardInput / rightInput are -1, 0 or +1 (W/S and D/A).
    // Diagonal movement is normalised so it is not faster. dt is in seconds.
    void walk(float forwardInput, float rightInput, float dt);
};
