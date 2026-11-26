// camera.cpp - first-person camera. See camera.h.
#include "game/camera.h"

static const float MAX_PITCH = radians(85.0f);   // stop just before straight up/down (view would flip)

Vec3 Camera::forward() const {
    // Spherical coordinates: yaw turns around the Y axis, pitch tilts up/down.
    // yaw = 0, pitch = 0  ->  (0, 0, -1) = north.
    return { std::cos(pitch) * std::sin(yaw),
             std::sin(pitch),
            -std::cos(pitch) * std::cos(yaw) };
}

Vec3 Camera::walkForward() const {
    return { std::sin(yaw), 0.0f, -std::cos(yaw) };
}

Vec3 Camera::right() const {
    // walkForward turned 90 degrees clockwise when seen from above.
    return { std::cos(yaw), 0.0f, std::sin(yaw) };
}

void Camera::look(double dx, double dy) {
    yaw   += (float)dx * mouseSensitivity;      // mouse right -> turn right
    pitch -= (float)dy * mouseSensitivity;      // GLFW's y grows DOWNWARD, so mouse up -> look up
    pitch = clampf(pitch, -MAX_PITCH, MAX_PITCH);
    // Keep yaw in (-pi, pi] so it never grows without limit.
    while (yaw >  PI) yaw -= 2.0f * PI;
    while (yaw <= -PI) yaw += 2.0f * PI;
}

void Camera::walk(float forwardInput, float rightInput, float dt) {
    Vec3 move = walkForward() * forwardInput + right() * rightInput;
    float len = length(move);
    if (len < 1e-6f) return;                    // no keys pressed
    move = move * (1.0f / len);                 // unit length: diagonals are not faster
    pos = pos + move * (moveSpeed * dt);
}
