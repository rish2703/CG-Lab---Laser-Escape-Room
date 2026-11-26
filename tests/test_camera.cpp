// test_camera.cpp - checks the camera conventions from PLAN.md section 8.
#include "game/camera.h"
#include <cstdio>

static int g_failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("CHECK FAILED (line %d): %s\n", __LINE__, #cond);    \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

static bool near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

int main() {
    Camera c;

    // yaw 0 looks north (-Z)
    CHECK(near(c.forward().x, 0) && near(c.forward().y, 0) && near(c.forward().z, -1));

    // increasing yaw turns right: yaw 90 degrees looks east (+X)
    c.yaw = radians(90.0f);
    CHECK(near(c.forward().x, 1) && near(c.forward().z, 0));
    // and "right" is then south (+Z)
    CHECK(near(c.right().x, 0) && near(c.right().z, 1));

    // positive pitch looks up
    c.yaw = 0; c.pitch = radians(30.0f);
    CHECK(c.forward().y > 0.49f && c.forward().y < 0.51f);
    // but W still walks horizontally
    CHECK(near(c.walkForward().y, 0));

    // pitch is clamped to 85 degrees however far the mouse moves
    c.pitch = 0;
    c.look(0, -100000.0);                        // mouse far UP
    CHECK(near(c.pitch, radians(85.0f)));
    c.look(0, 100000.0);                         // mouse far DOWN
    CHECK(near(c.pitch, -radians(85.0f)));

    // mouse to the right increases yaw (turns right)
    c.yaw = 0; c.look(100.0, 0);
    CHECK(c.yaw > 0);

    // yaw stays within (-pi, pi]
    c.yaw = 0; c.look(1000000.0, 0);
    CHECK(c.yaw <= PI + 1e-4f && c.yaw > -PI - 1e-4f);

    // walking: W moves north at yaw 0, D moves east, speed is 3 m/s
    Camera w; w.walk(1, 0, 1.0f);
    CHECK(near(w.pos.z, -3.0f) && near(w.pos.x, 0));
    Camera d; d.walk(0, 1, 1.0f);
    CHECK(near(d.pos.x, 3.0f) && near(d.pos.z, 0));
    CHECK(near(d.pos.y, 1.6f));                  // never changes height

    // diagonal movement is not faster than straight movement
    Camera g; g.walk(1, 1, 1.0f);
    CHECK(near(length(g.pos - Vec3{0, 1.6f, 0}), 3.0f));

    std::printf(g_failures == 0 ? "ALL CAMERA TESTS PASSED\n" : "%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
