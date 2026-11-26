// test_laser.cpp - unit tests for the laser maths and level solvability.
// Run with:  ctest --test-dir build -C Release --output-on-failure
//
// We do NOT use assert(): it is removed in Release builds. CHECK always runs,
// prints the failing line, and makes the program return a non-zero exit code.
#include "core/laser.h"
#include "core/levels.h"
#include "core/collision.h"
#include <cstdio>
#include <cmath>
#include <set>
#include <vector>

static int g_failures = 0;      // failed checks in total
static int g_testFails = 0;     // failed checks in the current test

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("    CHECK FAILED (line %d): %s\n", __LINE__, #cond); \
            ++g_failures; ++g_testFails;                                     \
        }                                                                    \
    } while (0)

static bool near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) < eps; }
static bool nearV(Vec3 a, Vec3 b, float eps = 1e-3f) {
    return near(a.x, b.x, eps) && near(a.y, b.y, eps) && near(a.z, b.z, eps);
}
// Unit direction of a segment.
static Vec3 segDir(const LaserSegment& s) { return normalize(s.b - s.a); }

// A 10 x 10 m room, 3 m high, like the real one.
static Room testRoom() { Room r; r.bounds = { { -5, 0, -5 }, { 5, 3, 5 } }; return r; }
static Mirror mirrorAt(float x, float z, float yawDeg) { Mirror m; m.pos = { x, 1.2f, z }; m.yawDeg = yawDeg; return m; }
// Sensor far away in a corner so it is not hit by accident.
static Sensor farSensor() { Sensor s; s.pos = { 4.5f, 1.2f, -4.5f }; s.radius = 0.4f; return s; }

// ---------------------------------------------------------------------------
// 1. Hand-checked example: yaw -45 turns a +X beam into +Z.
//    n = (sin -45, cos -45) = (-0.7071, 0.7071); d.n = -0.7071;
//    r = d - 2(d.n)n = (1,0) + 1.4142 * (-0.7071, 0.7071) = (0, 1)  -> +Z
static void test1_reflect45() {
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Mirror> mirrors = { mirrorAt(0, 0, -45) };
    Sensor s = farSensor();
    auto segs = traceLaser(e, mirrors, {}, testRoom(), s);
    CHECK(segs.size() == 2);
    if (segs.size() == 2) {
        CHECK(nearV(segs[0].b, { 0, 1.2f, 0 }));            // hits the mirror centre
        CHECK(nearV(segDir(segs[1]), { 0, 0, 1 }));         // leaves along +Z
        CHECK(near(segs[1].b.z, 5.0f));                     // and ends on the south wall
    }
}

// 2. The back of a mirror absorbs the beam.
//    yaw 90 -> n = (1, 0) faces +X; a beam travelling +X hits its back.
static void test2_backOfMirror() {
    Emitter e{ { -3, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Mirror> mirrors = { mirrorAt(0, 0, 90) };
    Sensor s = farSensor();
    auto segs = traceLaser(e, mirrors, {}, testRoom(), s);
    CHECK(segs.size() == 1);
    if (!segs.empty()) CHECK(near(segs[0].b.x, 0.0f));
}

// 3. With nothing in the way, the beam stops at the room wall.
static void test3_stopsAtWall() {
    Emitter e{ { 0, 1.2f, 0 }, { 1, 0, 0 } };
    Sensor s = farSensor();
    auto segs = traceLaser(e, {}, {}, testRoom(), s);
    CHECK(segs.size() == 1);
    if (!segs.empty()) {
        CHECK(near(segs[0].b.x, 5.0f));
        CHECK(near(segs[0].b.z, 0.0f));
        CHECK(near(segs[0].b.y, 1.2f));                     // stays at laser height
    }
    CHECK(!s.hit);
}

// 4. An obstacle between the emitter and the mirror blocks the beam.
static void test4_obstacleBlocks() {
    Emitter e{ { -3, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Mirror> mirrors = { mirrorAt(0, 0, -45) };
    std::vector<Box> obstacles = { { { -1.0f, 0, -0.5f }, { -0.5f, 3, 0.5f } } };
    Sensor s = farSensor();
    auto segs = traceLaser(e, mirrors, obstacles, testRoom(), s);
    CHECK(segs.size() == 1);                                // no reflection
    if (!segs.empty()) CHECK(near(segs[0].b.x, -1.0f));     // ends on the box face
}

// 5. Reaching the sensor sets hit = true; missing it leaves hit = false.
static void test5_sensor() {
    Emitter e{ { -3, 1.2f, 0 }, { 1, 0, 0 } };
    Sensor onPath;  onPath.pos  = { 3, 1.2f, 0 }; onPath.radius = 0.4f;
    auto segs = traceLaser(e, {}, {}, testRoom(), onPath);
    CHECK(onPath.hit);
    if (!segs.empty()) CHECK(near(segs.back().b.x, 2.6f));  // stops at the circle edge (3 - 0.4)

    Sensor offPath; offPath.pos = { 3, 1.2f, 2 }; offPath.radius = 0.4f;
    offPath.hit = true;                                     // must be reset by traceLaser
    traceLaser(e, {}, {}, testRoom(), offPath);
    CHECK(!offPath.hit);
}

// 6. Two mirrors in a chain: +X -> (yaw -45) -> +Z -> (yaw 135) -> +X.
//    Second mirror: n = (sin 135, cos 135) = (0.7071, -0.7071); d = (0,1);
//    r = (0,1) + 1.4142 * (0.7071, -0.7071) = (1, 0).
static void test6_twoMirrorChain() {
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Mirror> mirrors = { mirrorAt(0, 0, -45), mirrorAt(0, 3, 135) };
    Sensor s = farSensor();
    auto segs = traceLaser(e, mirrors, {}, testRoom(), s);
    CHECK(segs.size() == 3);
    if (segs.size() == 3) {
        CHECK(nearV(segDir(segs[1]), { 0, 0, 1 }));
        CHECK(nearV(segs[1].b, { 0, 1.2f, 3 }));
        CHECK(nearV(segDir(segs[2]), { 1, 0, 0 }));
        CHECK(near(segs[2].b.x, 5.0f));
    }
}

// 7. Two mirrors facing each other: the bounce cap stops an endless loop.
static void test7_bounceCap() {
    Emitter e{ { 0, 1.2f, 0 }, { 1, 0, 0 } };
    // East mirror faces west (yaw -90 -> n = (-1, 0)); west mirror faces east (yaw 90 -> n = (1, 0)).
    std::vector<Mirror> mirrors = { mirrorAt(2, 0, -90), mirrorAt(-2, 0, 90) };
    Sensor s = farSensor();
    const int maxBounces = 8;
    auto segs = traceLaser(e, mirrors, {}, testRoom(), s, maxBounces);
    CHECK((int)segs.size() == maxBounces + 1);              // first segment + one per bounce
    CHECK(!s.hit);
}

// 8. Every level: the solution yaws hit the sensor, the start yaws do not.
static void test8_levelsSolvable() {
    const auto& levels = allLevels();
    CHECK(!levels.empty());
    for (const Level& L : levels) {
        if (!L.cases.empty()) continue;                // levels with cases are checked in test_level2
        CHECK(L.solutionYawDeg.size() == L.mirrors.size());
        if (L.solutionYawDeg.size() != L.mirrors.size()) continue;
        std::vector<Box> blockers = laserBlockers(L, /*doorClosed=*/true);

        Sensor atStart = L.sensors[0];
        traceLaser(L.emitter, L.mirrors, blockers, L.room, atStart);
        if (atStart.hit) std::printf("    level '%s' starts already solved\n", L.name.c_str());
        CHECK(!atStart.hit);

        std::vector<Mirror> solved = L.mirrors;
        for (size_t i = 0; i < solved.size(); ++i) solved[i].yawDeg = L.solutionYawDeg[i];
        Sensor atSolution = L.sensors[0];
        traceLaser(L.emitter, solved, blockers, L.room, atSolution);
        if (!atSolution.hit) std::printf("    level '%s' is NOT solved by its solution yaws\n", L.name.c_str());
        CHECK(atSolution.hit);
    }
}

// 9. Hit info for the physics readout: incidence angle = reflection angle.
//    yaw -45: n = (-0.7071, 0.7071), beam +X -> incidence 45 degrees.
//    yaw -30: n = (-0.5, 0.866),     beam +X -> -d.n = 0.5 -> incidence 60 degrees.
static void test9_hitInfo() {
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    Sensor s = farSensor();

    std::vector<MirrorHit> hits;
    traceLaser(e, { mirrorAt(0, 0, -45) }, {}, testRoom(), s, 8, &hits);
    CHECK(hits.size() == 1);
    if (hits.size() == 1) {
        CHECK(hits[0].mirror == 0);
        CHECK(near(hits[0].incidenceDeg, 45.0f, 0.01f));
        CHECK(near(hits[0].reflectionDeg, 45.0f, 0.01f));
        CHECK(nearV(hits[0].point, { 0, 1.2f, 0 }));
    }

    hits.clear();
    traceLaser(e, { mirrorAt(0, 0, -30) }, {}, testRoom(), s, 8, &hits);
    CHECK(hits.size() == 1);
    if (hits.size() == 1) {
        CHECK(near(hits[0].incidenceDeg, 60.0f, 0.01f));
        CHECK(near(hits[0].reflectionDeg, 60.0f, 0.01f));
    }

    hits.clear();                                    // back of a mirror: no reflection, no hit record
    traceLaser(e, { mirrorAt(0, 0, 90) }, {}, testRoom(), s, 8, &hits);
    CHECK(hits.empty());
}

// 10. Lab furniture must stay clear of the solution beam (so props never hide or
//     cut the laser), with 0.15 m of margin around every prop.
static void test10_propsClearOfBeam() {
    for (const Level& L : allLevels()) {
        if (!L.cases.empty()) continue;                // levels with cases are checked in test_level2
        std::vector<Mirror> solved = L.mirrors;
        for (size_t i = 0; i < solved.size() && i < L.solutionYawDeg.size(); ++i)
            solved[i].yawDeg = L.solutionYawDeg[i];
        Sensor s = L.sensors[0];
        auto segs = traceLaser(L.emitter, solved, laserBlockers(L, true), L.room, s);
        CHECK(!segs.empty());
        for (const Prop& p : L.props) {
            Vec2 lo = toXZ(p.box.min) - Vec2{ 0.15f, 0.15f };
            Vec2 hi = toXZ(p.box.max) + Vec2{ 0.15f, 0.15f };
            for (const LaserSegment& seg : segs) {
                Vec2 a = toXZ(seg.a), b = toXZ(seg.b);
                float len = length(b - a);
                if (len < 1e-4f) continue;
                float tIn, tOut;
                bool hit = raySlab2D(a, normalize(b - a), lo, hi, tIn, tOut) && tOut > 0.0f && tIn < len;
                if (hit) std::printf("    a prop box is on the beam path (level '%s')\n", L.name.c_str());
                CHECK(!hit);
            }
        }
    }
}

// 11. Yaw wrapping keeps angles in (-180, 180].
static void test11_wrapYaw() {
    CHECK(near(wrapYawDeg(0.0f), 0.0f));
    CHECK(near(wrapYawDeg(180.0f), 180.0f));
    CHECK(near(wrapYawDeg(-180.0f), 180.0f));        // -180 and 180 are the same direction; we use +180
    CHECK(near(wrapYawDeg(185.0f), -175.0f));
    CHECK(near(wrapYawDeg(-185.0f), 175.0f));
    CHECK(near(wrapYawDeg(365.0f), 5.0f));
    CHECK(near(wrapYawDeg(-135.0f - 5.0f), -140.0f));
}

// 12. Shortcut audit. Tries EVERY combination of mirror angles in 5 degree steps (72 values per
//     mirror) and counts the combinations that reach the sensor. A "shortcut" is a solution in
//     which the beam does not bounce off all the mirrors (a mirror that could be left alone).
//     Levels with requireAllMirrors = true must have none. The numbers are printed for information.
static void test12_shortcutAudit() {
    for (const Level& L : allLevels()) {
        if (!L.cases.empty()) continue;                // levels with cases have their own audit in test_level2
        const int M = (int)L.mirrors.size();
        if (M > 3) {                                   // 72^4 = 27 million traces: too slow for a unit test
            std::printf("    level '%s': %d mirrors, audit skipped (too many combinations)\n", L.name.c_str(), M);
            continue;
        }
        const std::vector<Box> blockers = laserBlockers(L, true);
        const int N = 72;                              // yaw = -175, -170, ... 175, 180
        std::vector<int> idx(M, 0);
        int solutions = 0, shortcuts = 0;
        char firstShortcut[128] = "";

        while (true) {
            std::vector<Mirror> ms = L.mirrors;
            for (int i = 0; i < M; ++i) ms[i].yawDeg = -175.0f + 5.0f * idx[i];

            Sensor s = L.sensors[0];
            std::vector<MirrorHit> hits;
            traceLaser(L.emitter, ms, blockers, L.room, s, 8, &hits);
            if (s.hit) {
                ++solutions;
                std::set<int> used;                    // which mirrors the beam actually bounced off
                for (const MirrorHit& h : hits) used.insert(h.mirror);
                if ((int)used.size() < M) {
                    ++shortcuts;
                    if (firstShortcut[0] == '\0') {
                        int n = 0;
                        for (int i = 0; i < M && n < 100; ++i)
                            n += std::snprintf(firstShortcut + n, sizeof(firstShortcut) - n, "mirror %d = %.0f  ", i, ms[i].yawDeg);
                    }
                }
            }
            int d = 0;                                 // next combination (an odometer over the mirrors)
            while (d < M && ++idx[d] == N) { idx[d] = 0; ++d; }
            if (d == M) break;
        }

        std::printf("    level '%s': %d of %d angle combinations solve it, %d of them skip a mirror%s%s\n",
                    L.name.c_str(), solutions, (int)std::pow((double)N, M), shortcuts,
                    shortcuts ? "  e.g. " : "", firstShortcut);
        CHECK(solutions > 0);
        if (L.requireAllMirrors) CHECK(shortcuts == 0);
    }
}

// ---------------------------------------------------------------------------
static void run(const char* name, void (*fn)()) {
    g_testFails = 0;
    fn();
    std::printf("[%s] %s\n", g_testFails == 0 ? "PASS" : "FAIL", name);
}

int main() {
    run("1 yaw -45 turns +X into +Z",        test1_reflect45);
    run("2 back of mirror absorbs beam",      test2_backOfMirror);
    run("3 beam stops at room wall",          test3_stopsAtWall);
    run("4 obstacle blocks beam",             test4_obstacleBlocks);
    run("5 sensor hit / miss",                test5_sensor);
    run("6 two-mirror chain",                 test6_twoMirrorChain);
    run("7 bounce cap stops infinite loop",   test7_bounceCap);
    run("8 every level solvable, not pre-solved", test8_levelsSolvable);
    run("9 hit info: incidence = reflection angle", test9_hitInfo);
    run("10 props are clear of the solution beam", test10_propsClearOfBeam);
    run("11 yaw wraps into (-180, 180]", test11_wrapYaw);
    run("12 shortcut audit: levels that forbid shortcuts have none", test12_shortcutAudit);
    std::printf(g_failures == 0 ? "\nALL TESTS PASSED\n" : "\n%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
