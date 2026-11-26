// test_interaction.cpp - mirror picking (rays in the mirror's local frame) and hold-to-repeat.
#include "game/interaction.h"
#include <cstdio>

static int g_failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("CHECK FAILED (line %d): %s\n", __LINE__, #cond);    \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

static bool near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) < eps; }
static Mirror mirrorAt(float x, float z, float yawDeg) { Mirror m; m.pos = { x, 1.2f, z }; m.yawDeg = yawDeg; return m; }

int main() {
    // --- rayBox3D
    {
        float a, b;
        CHECK(rayBox3D({ 0, 0, -5 }, { 0, 0, 1 }, { -1, -1, -1 }, { 1, 1, 1 }, a, b));
        CHECK(near(a, 4.0f) && near(b, 6.0f));
        CHECK(!rayBox3D({ 3, 0, -5 }, { 0, 0, 1 }, { -1, -1, -1 }, { 1, 1, 1 }, a, b));   // passes beside it
        CHECK(rayBox3D({ 0, 0, 0 }, { 0, 0, 1 }, { -1, -1, -1 }, { 1, 1, 1 }, a, b));     // starts inside
        CHECK(a < 0.0f);
    }

    // --- rayMirror: unturned mirror at the origin, looking at it from the south (+Z, its front side)
    {
        Mirror m = mirrorAt(0, 0, 0);
        float t;
        CHECK(rayMirror({ 0, 1.6f, 3 }, { 0, 0, -1 }, m, t));
        CHECK(near(t, 2.85f));                                // front of the 0.3 thick box is at z = 0.15
        CHECK(!rayMirror({ 0, 2.5f, 3 }, { 0, 0, -1 }, m, t));   // above the top edge (2.0 m)
        CHECK(!rayMirror({ 1.0f, 1.6f, 3 }, { 0, 0, -1 }, m, t)); // beside it (half width is 0.6)
        CHECK(!rayMirror({ 0, 1.6f, 3 }, { 0, 0, 1 }, m, t));     // looking away from it
    }
    // --- rayMirror when turned: stand 2 m out along the normal and look straight at it
    {
        const float angles[] = { 45.0f, -135.0f, 90.0f, 30.0f };
        for (float yaw : angles) {
            Mirror m = mirrorAt(1, -2, yaw);
            Vec2 n = mirrorNormalXZ(yaw);
            Vec3 eye = m.pos + Vec3{ n.x * 2.0f, 0.4f, n.y * 2.0f };
            Vec3 dir = { -n.x, 0.0f, -n.y };                  // horizontal, straight at the mirror (unit length)
            float t;
            CHECK(rayMirror(eye, dir, m, t));
            CHECK(near(t, 1.85f));
        }
    }

    // --- findTargetedMirror
    {
        std::vector<Mirror> mirrors = { mirrorAt(0, 0, 0), mirrorAt(0, -1.5f, 0) };   // second one is behind the first
        Vec3 eye = { 0, 1.2f, 2.0f };
        Vec3 dir = { 0, 0, -1 };
        CHECK(findTargetedMirror(eye, dir, mirrors, {}) == 0);                       // nearest wins
        CHECK(findTargetedMirror({ 0, 1.2f, 4.0f }, dir, mirrors, {}) == -1);        // 3.85 m away: too far
        CHECK(findTargetedMirror({ 0, 1.2f, 3.1f }, dir, mirrors, {}) == 0);         // 2.95 m: just in range

        // a box between the eye and the mirror hides it...
        std::vector<Box> wall = { { { -1, 0, 0.8f }, { 1, 3, 1.0f } } };
        CHECK(findTargetedMirror(eye, dir, mirrors, wall) == -1);
        // ...but a low crate that the ray passes over does not
        std::vector<Box> crate = { { { -1, 0, 0.8f }, { 1, 0.5f, 1.0f } } };
        CHECK(findTargetedMirror(eye, dir, mirrors, crate) == 0);

        // aiming at empty space
        CHECK(findTargetedMirror(eye, { 1, 0, 0 }, mirrors, {}) == -1);
    }

    // --- HoldRepeat
    {
        HoldRepeat h;
        CHECK(h.update(true, 1.0f) == 0);              // never pressed: nothing happens
        h.press();
        CHECK(h.update(true, 0.1f) == 0);              // still in the 0.25 s initial delay
        CHECK(h.update(true, 0.1f) == 0);
        CHECK(h.update(true, 0.15f) >= 1);             // delay is over (0.35 s): first repeat
        h.press();
        CHECK(h.update(false, 0.5f) == 0);             // released: no steps
        CHECK(h.update(true, 0.5f) == 0);              // and the hold is over until pressed again

        // Holding for 1 s at 60 fps: 0.25 s delay, then 12 steps/s -> about 9 steps
        HoldRepeat g; g.press();
        int total = 0;
        for (int i = 0; i < 60; ++i) total += g.update(true, 1.0f / 60.0f);
        CHECK(total >= 8 && total <= 9);

        // Same result at a different frame rate (frame-rate independent): 30 fps
        HoldRepeat k; k.press();
        int total30 = 0;
        for (int i = 0; i < 30; ++i) total30 += k.update(true, 1.0f / 30.0f);
        CHECK(total30 >= 8 && total30 <= 9);
    }

    // ---- HoldRepeat with a custom interval: sliding repeats about 8 times per second, turning 12
    {
        HoldRepeat slide; slide.interval = 1.0f / 8.0f; slide.press();
        HoldRepeat turn;  turn.press();
        int slideSteps = 0, turnSteps = 0;
        for (int i = 0; i < 120; ++i) {                // 2 s at 60 fps: 0.25 s delay, then 1.75 s of repeating
            slideSteps += slide.update(true, 1.0f / 60.0f);
            turnSteps  += turn.update(true, 1.0f / 60.0f);
        }
        CHECK(slideSteps >= 13 && slideSteps <= 14);   // 1.75 s x 8 per second = 14
        CHECK(turnSteps  >= 20 && turnSteps  <= 21);   // 1.75 s x 12 per second = 21
        CHECK(slideSteps < turnSteps);
    }

    std::printf(g_failures == 0 ? "ALL INTERACTION TESTS PASSED\n" : "%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
