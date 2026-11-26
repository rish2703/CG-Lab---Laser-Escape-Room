// test_collision.cpp - player collision: pushing out of boxes, sliding, room limits.
#include "core/collision.h"
#include "core/levels.h"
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
    const float R = 0.3f;
    Box room{ { -5, 0, -5 }, { 5, 3, 5 } };

    // Far from a box: nothing happens.
    {
        Vec2 c{ 0, 0 };
        CHECK(!resolveCircleBox(c, R, { 1, -1 }, { 2, 1 }));
        CHECK(near(c.x, 0) && near(c.y, 0));
    }
    // Overlapping the face x = 1: pushed back to x = 0.7, z unchanged (this is the "slide").
    {
        Vec2 c{ 0.8f, 0.5f };
        CHECK(resolveCircleBox(c, R, { 1, -1 }, { 2, 1 }));
        CHECK(near(c.x, 0.7f) && near(c.y, 0.5f));
    }
    // Overlapping a CORNER: pushed out along the diagonal, ends exactly R from the corner.
    {
        Vec2 c{ 0.9f, 1.1f };                       // near the corner (1, 1)
        CHECK(resolveCircleBox(c, R, { 1, -1 }, { 2, 1 }));
        Vec2 corner{ 1, 1 };
        CHECK(near(length(c - corner), R));
    }
    // Centre inside the box: leaves through the nearest face.
    {
        Vec2 c{ 1.1f, 0.0f };                       // 0.1 from the face x = 1
        CHECK(resolveCircleBox(c, R, { 1, -1 }, { 2, 1 }));
        CHECK(near(c.x, 0.7f));
    }

    // Room limits: the centre may not get closer than R to a wall.
    {
        Vec2 c{ 9.0f, -9.0f };
        resolvePlayer(c, R, {}, room);
        CHECK(near(c.x, 4.7f) && near(c.y, -4.7f));
    }

    // Walking diagonally into a wall slides along it: x is stopped, z keeps going.
    {
        Vec2 c{ 4.0f, 0.0f };
        for (int i = 0; i < 100; ++i) {             // 100 small steps towards (+x, +z)
            c.x += 0.05f; c.y += 0.05f;
            resolvePlayer(c, R, {}, room);
        }
        CHECK(near(c.x, 4.7f));                     // stopped by the east wall
        CHECK(c.y > 4.0f);                          // but kept moving south (clamped by the south wall at 4.7)
    }

    // Level 1: the player cannot enter the pillar, the alcove walls or the closed door.
    {
        const Level& L = allLevels()[0];
        auto blockers = playerBlockers(L, L.mirrors, 0.0f);

        const float pillarSouthFace = L.obstacles[0].min.z;   // the pillar is the first obstacle (north face z = 2.7)
        Vec2 c{ 0.0f, 2.0f };                       // walking south into the pillar
        for (int i = 0; i < 40; ++i) { c.y += 0.05f; resolvePlayer(c, R, blockers, L.room.bounds); }
        CHECK(near(c.y, pillarSouthFace - R));

        Vec2 d{ 0.0f, 3.0f };                       // walking south into the closed door at z = 4.0
        d.x = 0.0f;
        for (int i = 0; i < 40; ++i) { d.y += 0.05f; resolvePlayer(d, R, blockers, L.room.bounds); }
        CHECK(near(d.y, 4.0f - R));

        // With the door open (> 0.9) the player can walk into the alcove.
        auto openBlockers = playerBlockers(L, L.mirrors, 1.0f);
        Vec2 e{ 0.0f, 3.0f };
        for (int i = 0; i < 40; ++i) { e.y += 0.05f; resolvePlayer(e, R, openBlockers, L.room.bounds); }
        CHECK(e.y > 4.5f);
        CHECK(e.x > L.exitZone.min.x && e.x < L.exitZone.max.x);

        // A mirror's stand is solid too (0.8 x 0.8 around the mirror centre).
        Vec2 m{ -2.5f + 1.5f, 3.0f };               // east of mirror A, walking west into it
        for (int i = 0; i < 60; ++i) { m.x -= 0.05f; resolvePlayer(m, R, blockers, L.room.bounds); }
        CHECK(near(m.x, -2.5f + 0.4f + R));
    }

    // ---- overlap tests used when a mirror slides on its rail
    {
        // circle vs box: overlapping, just touching (not overlapping), and clear
        CHECK(circleOverlapsBox({ 0.8f, 0.0f }, R, { 1, -1 }, { 2, 1 }));          // 0.2 from the face, radius 0.3
        CHECK(!circleOverlapsBox({ 0.7f, 0.0f }, R, { 1, -1 }, { 2, 1 }));         // exactly touching
        CHECK(!circleOverlapsBox({ 0.0f, 0.0f }, R, { 1, -1 }, { 2, 1 }));
        CHECK(circleOverlapsBox({ 1.5f, 0.0f }, R, { 1, -1 }, { 2, 1 }));          // centre inside
        CHECK(circleOverlapsBox({ 0.9f, 1.1f }, R, { 1, -1 }, { 2, 1 }));          // near a corner (distance 0.14)
        CHECK(!circleOverlapsBox({ 0.7f, 1.3f }, R, { 1, -1 }, { 2, 1 }));         // corner distance 0.42

        // box vs box
        CHECK(boxesOverlap2D({ 0, 0 }, { 2, 2 }, { 1, 1 }, { 3, 3 }));             // partly overlapping
        CHECK(boxesOverlap2D({ 0, 0 }, { 2, 2 }, { 0.5f, 0.5f }, { 1, 1 }));       // one inside the other
        CHECK(!boxesOverlap2D({ 0, 0 }, { 2, 2 }, { 2, 0 }, { 3, 2 }));            // sharing an edge only
        CHECK(!boxesOverlap2D({ 0, 0 }, { 2, 2 }, { 3, 3 }, { 4, 4 }));            // far apart
        CHECK(!boxesOverlap2D({ 0, 0 }, { 2, 2 }, { 1, 3 }, { 3, 4 }));            // overlap on x only
    }

    std::printf(g_failures == 0 ? "ALL COLLISION TESTS PASSED\n" : "%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
