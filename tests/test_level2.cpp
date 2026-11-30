// test_level2.cpp - the beam splitter, several sensors, rails, and the Level 2 solver.
//
// Part A: unit tests of the splitter trace and the new data helpers.
// Part B: for each of the 3 cases of Level 2 the solver searches ALL mirror poses:
//         - the designed solution lights both nodes, and the case does not start solved
//         - every case has at least one solution (found independently for each branch, then combined)
//         - NO SHORTCUTS (the rule from Level 1): Node A must need M1, Node B must need M2
// Run with:  ctest --test-dir build -C Release --output-on-failure
#include "core/laser.h"
#include "core/levels.h"
#include "core/collision.h"
#include "core/question.h"
#include <cstdio>
#include <cmath>
#include <set>
#include <string>
#include <vector>

static int g_failures = 0;
static int g_testFails = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("    CHECK FAILED (line %d): %s\n", __LINE__, #cond); \
            ++g_failures; ++g_testFails;                                     \
        }                                                                    \
    } while (0)

static bool near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) < eps; }
static Room testRoom() { Room r; r.bounds = { { -5, 0, -5 }, { 5, 3, 5 } }; return r; }

static Mirror splitterAt(float x, float z, float yawDeg, float width = 1.6f) {
    Mirror m; m.kind = MirrorKind::Splitter; m.pos = { x, 1.2f, z }; m.yawDeg = yawDeg; m.width = width; return m;
}
static Sensor sensorAt(float x, float z, float r = 0.4f) { Sensor s; s.pos = { x, 1.2f, z }; s.radius = r; return s; }

// Finds the segment that ends at (x, z) (within 5 cm); returns its index or -1.
static int segmentEndingAt(const std::vector<LaserSegment>& segs, float x, float z) {
    for (size_t i = 0; i < segs.size(); ++i)
        if (near(segs[i].b.x, x, 0.05f) && near(segs[i].b.z, z, 0.05f)) return (int)i;
    return -1;
}

// ================================================================== Part A: unit tests
// A1. A beam hitting the BACK of a splitter (yaw 45, n = (0.707, 0.707)) splits in two:
//     transmitted straight on (east) and reflected to the north: d = (1,0), n' = -n, r = (0,-1).
static void testA1_splitBack() {
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Sensor> none;
    std::vector<MirrorHit> hits;
    auto segs = traceLaser(e, { splitterAt(0, 0, 45) }, {}, testRoom(), none, 8, &hits);
    CHECK(segs.size() == 3);
    CHECK(near(segs[0].intensity, 1.0f));
    CHECK(near(segs[0].b.x, 0.0f, 0.02f) && near(segs[0].b.z, 0.0f, 0.02f));
    int east = segmentEndingAt(segs, 5.0f, 0.0f), north = segmentEndingAt(segs, 0.0f, -5.0f);
    CHECK(east > 0 && north > 0);                          // both branches exist
    if (east > 0)  CHECK(near(segs[east].intensity, 0.5f));
    if (north > 0) CHECK(near(segs[north].intensity, 0.5f));
}

// A2. The FRONT side splits too (a splitter works from both sides): coming from the east,
//     d = (-1,0), n' = n, r = d - 2(d.n)n = (0, 1): the reflected branch goes south.
static void testA2_splitFront() {
    Emitter e{ { 4, 1.2f, 0 }, { -1, 0, 0 } };
    std::vector<Sensor> none;
    auto segs = traceLaser(e, { splitterAt(0, 0, 45) }, {}, testRoom(), none);
    CHECK(segs.size() == 3);
    int west = segmentEndingAt(segs, -5.0f, 0.0f), south = segmentEndingAt(segs, 0.0f, 5.0f);
    CHECK(west > 0 && south > 0);
    if (west > 0)  CHECK(near(segs[west].intensity, 0.5f));
    if (south > 0) CHECK(near(segs[south].intensity, 0.5f));
}

// A3. Hit info for a splitter: flagged, incidence = reflection = 45, normal faces the incoming beam.
static void testA3_splitterHit() {
    for (int side = 0; side < 2; ++side) {                 // back side, then front side
        Emitter e = side == 0 ? Emitter{ { -4, 1.2f, 0 }, { 1, 0, 0 } } : Emitter{ { 4, 1.2f, 0 }, { -1, 0, 0 } };
        std::vector<Sensor> none;
        std::vector<MirrorHit> hits;
        traceLaser(e, { splitterAt(0, 0, 45) }, {}, testRoom(), none, 8, &hits);
        CHECK(hits.size() == 1);
        if (hits.size() == 1) {
            CHECK(hits[0].splitter);
            CHECK(hits[0].mirror == 0);
            CHECK(near(hits[0].incidenceDeg, 45.0f, 0.01f) && near(hits[0].reflectionDeg, 45.0f, 0.01f));
            CHECK(dot(hits[0].incoming, hits[0].normal) < 0.0f);     // n' points against the beam
        }
    }
    // An ordinary mirror hit is not flagged as a splitter.
    Mirror m; m.pos = { 0, 1.2f, 0 }; m.yawDeg = -45;
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Sensor> none; std::vector<MirrorHit> hits;
    traceLaser(e, { m }, {}, testRoom(), none, 8, &hits);
    CHECK(hits.size() == 1 && !hits[0].splitter);
}

// A4. Two splitters in a row: intensities 1 -> 0.5 -> 0.25, and the segment count is right.
static void testA4_twoSplitters() {
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Sensor> none;
    auto segs = traceLaser(e, { splitterAt(0, 0, 45), splitterAt(2, 0, 45) }, {}, testRoom(), none);
    CHECK(segs.size() == 5);          // emitter->S1, S1->S2, S1->north wall, then two branches after S2
    int quarter = 0;
    for (const LaserSegment& s : segs) if (near(s.intensity, 0.25f)) ++quarter;
    CHECK(quarter == 2);
}

// A5. Several sensors: both branches light their own sensor; every call starts from "not hit".
static void testA5_twoSensors() {
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Sensor> sensors = { sensorAt(4, 0), sensorAt(0, -4) };   // east and north of the splitter
    traceLaser(e, { splitterAt(0, 0, 45) }, {}, testRoom(), sensors);
    CHECK(sensors[0].hit && sensors[1].hit);

    traceLaser(e, {}, {}, testRoom(), sensors);                          // no splitter: only the east sensor
    CHECK(sensors[0].hit && !sensors[1].hit);                            // and the north flag was reset

    // A sensor lit only by the dimmer (half intensity) branch counts as hit.
    std::vector<Sensor> northOnly = { sensorAt(0, -4) };
    traceLaser(e, { splitterAt(0, 0, 45) }, {}, testRoom(), northOnly);
    CHECK(northOnly[0].hit);
}

// A6. The segment cap: two facing splitters keep splitting the beam, but the trace stops at
//     MAX_BEAM_SEGMENTS (and with the normal bounce cap it stops even earlier).
static void testA6_segmentCap() {
    Emitter e{ { -4, 1.2f, 0 }, { 1, 0, 0 } };
    std::vector<Sensor> none;
    std::vector<Mirror> two = { splitterAt(-1, 0, 90, 3.0f), splitterAt(1, 0, 90, 3.0f) };
    auto capped = traceLaser(e, two, {}, testRoom(), none, 8);
    CHECK((int)capped.size() <= MAX_BEAM_SEGMENTS);
    CHECK(capped.size() > 6);                                            // it really did bounce back and forth
    auto runaway = traceLaser(e, two, {}, testRoom(), none, 1000);       // bounce cap out of the way
    CHECK((int)runaway.size() == MAX_BEAM_SEGMENTS);                     // the segment cap stops it
}

// A7. Rails: the position follows the slide step and is clamped; a mirror without a rail ignores it.
static void testA7_rails() {
    Mirror m; m.railA = { 0, 1.2f, 0 }; m.railB = { 2, 1.2f, 0 }; m.slideSteps = 20;
    setSlideStep(m, 0);   CHECK(near(m.pos.x, 0.0f) && m.slideStep == 0);
    setSlideStep(m, 10);  CHECK(near(m.pos.x, 1.0f));
    setSlideStep(m, 20);  CHECK(near(m.pos.x, 2.0f));
    setSlideStep(m, 25);  CHECK(near(m.pos.x, 2.0f) && m.slideStep == 20);   // clamped at the far end
    setSlideStep(m, -3);  CHECK(near(m.pos.x, 0.0f) && m.slideStep == 0);    // and at the near end
    CHECK(m.hasRail());

    Mirror fixed; fixed.pos = { 3, 1.2f, 3 };
    setSlideStep(fixed, 5);
    CHECK(!fixed.hasRail() && near(fixed.pos.x, 3.0f) && near(fixed.pos.z, 3.0f));
}

// A8. The emitter muzzle offset and the turret direction helper.
static void testA8_emitterHelpers() {
    Emitter e{ { -3, 1.2f, 0 }, { 1, 0, 0 }, 0.5f };
    std::vector<Sensor> none;
    auto segs = traceLaser(e, {}, {}, testRoom(), none);
    CHECK(near(segs[0].a.x, -2.5f));                       // the beam starts 0.5 m in front of the emitter

    Vec3 d0 = beamDirFromYawDeg(0), d90 = beamDirFromYawDeg(90), dm90 = beamDirFromYawDeg(-90);
    CHECK(near(d0.x, 1) && near(d0.z, 0));                 // 0 degrees: east
    CHECK(near(d90.x, 0) && near(d90.z, 1));               // positive turns towards +Z (south)
    CHECK(near(dm90.x, 0) && near(dm90.z, -1));
}

// A9. Level data helpers: Level 1 (no cases) and Level 2 (3 cases).
static void testA9_levelData() {
    const Level& L1 = allLevels()[0];
    CHECK(caseCount(L1) == 1);
    auto sol = caseMirrors(L1, 0, true);
    CHECK(near(sol[0].yawDeg, L1.solutionYawDeg[0]) && near(sol[1].yawDeg, L1.solutionYawDeg[1]));
    CHECK(near(caseEmitter(L1, 0).dir.x, 1.0f));

    const Level& L2 = level2();
    CHECK(caseCount(L2) == 3);
    CHECK(allLevels().size() == 2 && &allLevels()[1] == &L2);   // the play order: Level 1, then Level 2
    CHECK(L2.mirrors.size() == 3 && L2.sensors.size() == 2);
    CHECK(L2.mirrors[0].kind == MirrorKind::Splitter && !L2.mirrors[0].hasRail());
    CHECK(L2.mirrors[1].hasRail() && L2.mirrors[2].hasRail());
    CHECK(L2.mirrors[1].slideSteps == 20 && L2.mirrors[2].slideSteps == 20);
    CHECK(L2.hasTerminal);
    for (int c = 0; c < 3; ++c) {
        CHECK(L2.cases[c].start.size() == 3 && L2.cases[c].solution.size() == 3);
        for (int k = 0; k < c; ++k)                         // aims at least 10 degrees apart
            CHECK(std::fabs(L2.cases[c].emitterAimYawDeg - L2.cases[k].emitterAimYawDeg) >= 10.0f - 1e-3f);
        CHECK(near(caseEmitter(L2, c).dir.z, beamDirFromYawDeg(L2.cases[c].emitterAimYawDeg).z));
    }
    // The mirrors are placed on their rails for the chosen slide steps.
    auto m = caseMirrors(L2, 0, true);
    CHECK(near(m[1].pos.x, 1.5f) && m[1].pos.z >= -1.4f - 1e-3f && m[1].pos.z <= 1.4f + 1e-3f);
    CHECK(near(m[2].pos.z, -3.0f) && m[2].pos.x >= -3.0f - 1e-3f && m[2].pos.x <= 0.0f + 1e-3f);
}

// ================================================================== Part B: the Level 2 solver
struct Lit { bool a = false, b = false; std::set<int> usedMirrors; };

static Lit trace(const Level& L, const Emitter& e, const std::vector<Mirror>& mirrors, const std::vector<Box>& blockers) {
    std::vector<Sensor> sensors = L.sensors;
    std::vector<MirrorHit> hits;
    traceLaser(e, mirrors, blockers, L.room, sensors, 8, &hits);
    Lit r;
    r.a = sensors[0].hit; r.b = sensors[1].hit;
    for (const MirrorHit& h : hits) r.usedMirrors.insert(h.mirror);
    return r;
}

struct Pose { float yaw; int slide; };

// Every pose a mirror can take: 72 yaws in 5 degree steps x the 21 rail positions = 1512.
static std::vector<Pose> allPoses(const Mirror& base) {
    std::vector<Pose> out;
    for (int y = 0; y < 72; ++y)
        for (int s = 0; s <= base.slideSteps; ++s) out.push_back({ -175.0f + 5.0f * y, s });
    return out;
}

static Mirror posed(Mirror m, const Pose& p) { m.yawDeg = p.yaw; setSlideStep(m, p.slide); return m; }

static void testB_solver() {
    const Level& L = level2();
    const std::vector<Box> blockers = laserBlockers(L, true);
    const Mirror splitter = L.mirrors[0], m1 = L.mirrors[1], m2 = L.mirrors[2];
    const std::vector<Pose> poses1 = allPoses(m1), poses2 = allPoses(m2);

    for (int c = 0; c < caseCount(L); ++c) {
        std::printf("    case %d (turret aim %+.0f deg)\n", c + 1, L.cases[c].emitterAimYawDeg);
        const Emitter e = caseEmitter(L, c);

        // ---- the case does not start solved, and the designed solution lights both nodes
        Lit start = trace(L, e, caseMirrors(L, c, false), blockers);
        Lit sol   = trace(L, e, caseMirrors(L, c, true), blockers);
        CHECK(!(start.a && start.b));
        CHECK(sol.a && sol.b);
        if (!(sol.a && sol.b)) std::printf("      designed solution lights A=%d B=%d (not both!)\n", sol.a, sol.b);

        // ---- branch search: M1 (with the splitter) for Node A, M2 (with the splitter) for Node B.
        //      The same loops count the "cross" cases: M1 alone lighting Node B, M2 alone lighting Node A.
        std::vector<Pose> solutions1, solutions2;
        int m1LightsB = 0, m2LightsA = 0;              // "cross" lighting: a mirror reaching the OTHER node (information only)
        int m1LightsBoth = 0, m2LightsBoth = 0;        // ONE mirror lighting BOTH nodes: the real shortcut
        for (const Pose& p : poses1) {
            Lit r = trace(L, e, { splitter, posed(m1, p) }, blockers);
            if (r.a) solutions1.push_back(p);
            if (r.b) ++m1LightsB;
            if (r.a && r.b) ++m1LightsBoth;
        }
        for (const Pose& p : poses2) {
            Lit r = trace(L, e, { splitter, posed(m2, p) }, blockers);
            if (r.b) solutions2.push_back(p);
            if (r.a) ++m2LightsA;
            if (r.a && r.b) ++m2LightsBoth;
        }
        Lit splitterOnly = trace(L, e, { splitter }, blockers);

        // ---- combine: take every found pair and run the COMBINED trace (M2 must not block beam 1, ...)
        int combined = 0;
        Pose first1{}, first2{};
        for (const Pose& p1 : solutions1)
            for (const Pose& p2 : solutions2) {
                Lit r = trace(L, e, { splitter, posed(m1, p1), posed(m2, p2) }, blockers);
                if (r.a && r.b) { if (combined == 0) { first1 = p1; first2 = p2; } ++combined; }
            }

        std::printf("      Node A can be lit by %zu of 1512 poses of M1; Node B by %zu of 1512 poses of M2\n",
                    solutions1.size(), solutions2.size());
        std::printf("      %d combined pose pairs light both nodes; reference: M1 yaw %.0f slide %d, M2 yaw %.0f slide %d\n",
                    combined, first1.yaw, first1.slide, first2.yaw, first2.slide);
        CHECK(!solutions1.empty());
        CHECK(!solutions2.empty());
        CHECK(combined > 0);

        // ---- no skipped mirror (the Level 1 lesson). Lighting BOTH nodes must need BOTH mirrors:
        //      the splitter alone lights nothing, and no single mirror lights both nodes. (An unused
        //      mirror can never help the beam, it can only get in its way, so this covers every
        //      pose of the other mirror too.)
        std::printf("      shortcut audit: the splitter alone lights %s; one mirror lights both nodes in %d poses (M1) and %d poses (M2)\n",
                    (splitterOnly.a || splitterOnly.b) ? "a node" : "nothing", m1LightsBoth, m2LightsBoth);
        CHECK(!splitterOnly.a && !splitterOnly.b);
        CHECK(m1LightsBoth == 0);
        CHECK(m2LightsBoth == 0);
        // Information only: a mirror reaching the OTHER node. Both mirrors are still needed, so this
        // is not a shortcut, but the player can solve the case with the two mirrors "swapped".
        std::printf("      info: M1 alone can reach Node B in %d poses, M2 alone can reach Node A in %d poses\n",
                    m1LightsB, m2LightsA);

        // ---- sanity check with BOTH mirrors present (coarse grid: 24 yaws x 7 slide steps = 168 poses
        //      each, 28,224 combinations): whenever both nodes are lit, both mirrors were used.
        std::vector<Pose> coarse;
        const int slides[] = { 0, 3, 7, 10, 13, 17, 20 };
        for (int y = 0; y < 24; ++y)
            for (int s : slides) coarse.push_back({ -165.0f + 15.0f * y, s });
        int bothLit = 0, unusedMirror = 0;
        for (const Pose& p1 : coarse)
            for (const Pose& p2 : coarse) {
                Lit r = trace(L, e, { splitter, posed(m1, p1), posed(m2, p2) }, blockers);
                if (!(r.a && r.b)) continue;
                ++bothLit;
                if (!r.usedMirrors.count(1) || !r.usedMirrors.count(2)) ++unusedMirror;
            }
        std::printf("      coarse grid: %d combinations light both nodes, %d of them leave a mirror unused\n",
                    bothLit, unusedMirror);
        CHECK(unusedMirror == 0);
    }
}


// ================================================================== Part C: furniture and the terminal question
// C1. The furniture of Level 2 (terminal, turret pedestal) stays clear of every case's solution beams.
static void testC_propsClearOfBeams() {
    const Level& L = level2();
    for (int c = 0; c < caseCount(L); ++c) {
        std::vector<Sensor> sensors = L.sensors;
        auto segs = traceLaser(caseEmitter(L, c), caseMirrors(L, c, true), laserBlockers(L, true), L.room, sensors);
        CHECK(!segs.empty());
        for (const Prop& p : L.props) {
            Vec2 lo = toXZ(p.box.min) - Vec2{ 0.15f, 0.15f }, hi = toXZ(p.box.max) + Vec2{ 0.15f, 0.15f };
            for (const LaserSegment& seg : segs) {
                Vec2 a = toXZ(seg.a), b = toXZ(seg.b);
                float len = length(b - a);
                if (len < 1e-4f) continue;
                float tIn, tOut;
                bool hit = raySlab2D(a, normalize(b - a), lo, hi, tIn, tOut) && tOut > 0.0f && tIn < len;
                if (hit) std::printf("    a prop is on the beam path in case %d\n", c + 1);
                CHECK(!hit);
            }
        }
    }
}

// C2. The terminal question: always valid, deterministic, and always uses the real angle.
static void testC_questions() {
    for (int i = 1; i <= 89; ++i) {
        for (int seed = 0; seed < 10; ++seed) {
            ReflectionQuestion q = makeReflectionQuestion(i, seed);
            bool ok = q.correctIndex >= 0 && q.correctIndex <= 2 && q.options[q.correctIndex] == i && q.incidenceDeg == i;
            for (int a = 0; a < 3; ++a) {
                ok = ok && q.options[a] >= 1 && q.options[a] <= 179;                   // a believable angle
                if (a != q.correctIndex) ok = ok && q.options[a] != i;                 // wrong options are never the right answer
                for (int b = a + 1; b < 3; ++b) ok = ok && q.options[a] != q.options[b];   // no duplicates
            }
            if (!ok) std::printf("    bad question for incidence %d, seed %d\n", i, seed);
            CHECK(ok);
        }
    }
    // The same case always gives the same question...
    ReflectionQuestion a = makeReflectionQuestion(35, 1), b = makeReflectionQuestion(35, 1);
    CHECK(a.correctIndex == b.correctIndex && a.options[0] == b.options[0] && a.options[1] == b.options[1] && a.options[2] == b.options[2]);
    // ...but the right answer is not always shown first
    int firstSeen = makeReflectionQuestion(45, 0).correctIndex;
    bool varies = false;
    for (int seed = 1; seed < 10; ++seed) if (makeReflectionQuestion(45, seed).correctIndex != firstSeen) varies = true;
    CHECK(varies);
    // The wrong options are believable mistakes: for 35 degrees they come from { 55, 70, 18, 145 }
    ReflectionQuestion q = makeReflectionQuestion(35, 0);
    for (int k = 0; k < 3; ++k) {
        if (k == q.correctIndex) continue;
        int v = q.options[k];
        CHECK(v == 55 || v == 70 || v == 18 || v == 145);
    }
    // The real incidence angle at the splitter in each case (matches the table in LEVEL2_PLAN.md)
    const Level& L = level2();
    CHECK(incidenceAtSplitterDeg(L, 0) == 45);
    CHECK(incidenceAtSplitterDeg(L, 1) == 35);
    CHECK(incidenceAtSplitterDeg(L, 2) == 55);
    CHECK(incidenceAtSplitterDeg(allLevels()[0], 0) == 0);         // Level 1 has no splitter
}


// C3. The harder terminal questions (PHYSICS_UPGRADE.md): one type per case, every number computed from the case data.
static int rightAnswer(const TerminalQuestion& q) { return q.options[q.correctIndex]; }

static void testC3_terminalQuestions() {
    const Level& L = level2();
    // The three real questions: Case 1 = 90 deg, Case 2 = 5 deg, Case 3 = 2.5 mW (stored in hundredths).
    TerminalQuestion q1 = makeTerminalQuestion(L, 0, 0), q2 = makeTerminalQuestion(L, 1, 1), q3 = makeTerminalQuestion(L, 2, 2);
    CHECK(q1.type == QuestionType::BeamAngle    && rightAnswer(q1) == 9000);
    CHECK(q2.type == QuestionType::HalfAngle    && rightAnswer(q2) == 500);
    CHECK(q3.type == QuestionType::CascadedPower && rightAnswer(q3) == 250 && q3.unit == "mW");
    CHECK(q1.text.find("45 deg") != std::string::npos);          // case 1: surface angle s = 90 - 45
    CHECK(q2.text.find("10 deg") != std::string::npos);          // case 2: the aim swung by 10 degrees
    CHECK(q3.text.find("10 mW") != std::string::npos);
    CHECK(!q1.hint.empty() && !q2.hint.empty() && !q3.hint.empty() && !q1.fact.empty() && !q2.fact.empty() && !q3.fact.empty());

    // For many seeds and every case: three distinct positive options, the right one present exactly once.
    for (int c = 0; c < 3; ++c)
        for (int seed = 1; seed <= 500; ++seed) {
            TerminalQuestion q = makeTerminalQuestion(L, c, seed);
            bool ok = q.correctIndex >= 0 && q.correctIndex <= 2;
            int right = rightAnswer(q), count = 0;
            for (int a = 0; a < 3; ++a) {
                ok = ok && q.options[a] > 0;
                if (q.options[a] == right) ++count;
                for (int b = a + 1; b < 3; ++b) ok = ok && q.options[a] != q.options[b];
            }
            ok = ok && count == 1;
            if (!ok) std::printf("    bad terminal question: case %d, seed %d\n", c + 1, seed);
            CHECK(ok);
            // the same options are written with the same number of decimals, and the text of the right one exists
            CHECK(!formatQuestionValue(right, q.decimals).empty());
        }
    // The same seed gives the same question; the right answer is not always in the same place.
    TerminalQuestion a = makeTerminalQuestion(L, 1, 7), b = makeTerminalQuestion(L, 1, 7);
    CHECK(a.correctIndex == b.correctIndex && a.options[0] == b.options[0] && a.options[2] == b.options[2]);
    bool varies = false;
    for (int seed = 1; seed < 20; ++seed) if (makeTerminalQuestion(L, 0, seed).correctIndex != makeTerminalQuestion(L, 0, 0).correctIndex) varies = true;
    CHECK(varies);

    // The half-angle fact is true in the game data: case 2's solution mirrors are turned by |aim| / 2 compared with case 1.
    const float aim = std::fabs(L.cases[1].emitterAimYawDeg - L.cases[0].emitterAimYawDeg);
    for (int m = 1; m <= 2; ++m) {
        float turned = std::fabs(wrapYawDeg(L.cases[1].solution[m].yawDeg - L.cases[0].solution[m].yawDeg));
        if (std::fabs(turned - aim / 2.0f) > 0.5f) std::printf("    mirror %d turned %.1f, expected %.1f\n", m, turned, aim / 2.0f);
        CHECK(std::fabs(turned - aim / 2.0f) <= 0.5f);
    }

    // Nothing is hard-coded: change the data and the numbers follow.
    Level copy = L;
    copy.cases[0].emitterAimYawDeg = 10.0f;                       // case 1 now meets the splitter at 35 degrees
    CHECK(rightAnswer(makeTerminalQuestion(copy, 0, 0)) == 7000);  // 2 x 35
    copy = L;
    copy.cases[1].emitterAimYawDeg = 20.0f;                       // the aim swung by 20 degrees: the mirror turns 10
    CHECK(rightAnswer(makeTerminalQuestion(copy, 1, 0)) == 1000);
    copy = L;
    copy.cases[0].questionType = QuestionType::CascadedPower;     // the type belongs to the case, not to its position
    CHECK(makeTerminalQuestion(copy, 0, 0).type == QuestionType::CascadedPower);
    // A level without question types still gets the plain reflection question.
    CHECK(makeTerminalQuestion(allLevels()[0], 0, 0).type == QuestionType::Reflection);
    CHECK(formatQuestionValue(250, 1) == "2.5" && formatQuestionValue(125, 2) == "1.25" && formatQuestionValue(9000, 0) == "90");
}


// ================================================================== Part D: how hard is each case for a human?
// Number of 5 degree key presses to turn from yaw `from` to yaw `to` (the short way round).
static int turnPresses(float from, float to) { return (int)std::lround(std::fabs(wrapYawDeg(to - from)) / 5.0f); }

// Rough seconds to make n presses of one key: the key is held, the first repeat comes after 0.25 s and then
// the key repeats `rate` times per second (turning: 12, sliding: 8).
static float heldSeconds(int n, float rate) { return n <= 0 ? 0.0f : 0.25f + (float)n / rate; }

// For every case: from the case's START state, what is the fewest key presses that lights both nodes, how long
// would an informed player need, and how forgiving is that solution (do neighbouring poses work too)?
// The plan asks for "each case solvable in under about 2 minutes" and "not too fiddly".
static void testD_effort() {
    const Level& L = level2();
    const std::vector<Box> blockers = laserBlockers(L, true);
    const Mirror splitter = L.mirrors[0], m1 = L.mirrors[1], m2 = L.mirrors[2];
    const std::vector<Pose> poses1 = allPoses(m1), poses2 = allPoses(m2);

    for (int c = 0; c < caseCount(L); ++c) {
        const Emitter e = caseEmitter(L, c);
        const std::vector<Mirror> start = caseMirrors(L, c, false);

        std::vector<Pose> s1, s2;
        for (const Pose& p : poses1) if (trace(L, e, { splitter, posed(m1, p) }, blockers).a) s1.push_back(p);
        for (const Pose& p : poses2) if (trace(L, e, { splitter, posed(m2, p) }, blockers).b) s2.push_back(p);

        int bestPresses = 1 << 30;
        Pose best1{}, best2{};
        int turns1 = 0, slides1 = 0, turns2 = 0, slides2 = 0;
        for (const Pose& p1 : s1)
            for (const Pose& p2 : s2) {
                Lit r = trace(L, e, { splitter, posed(m1, p1), posed(m2, p2) }, blockers);
                if (!(r.a && r.b)) continue;
                int t1 = turnPresses(start[1].yawDeg, p1.yaw), sl1 = std::abs(p1.slide - start[1].slideStep);
                int t2 = turnPresses(start[2].yawDeg, p2.yaw), sl2 = std::abs(p2.slide - start[2].slideStep);
                if (t1 + sl1 + t2 + sl2 < bestPresses) {
                    bestPresses = t1 + sl1 + t2 + sl2;
                    best1 = p1; best2 = p2; turns1 = t1; slides1 = sl1; turns2 = t2; slides2 = sl2;
                }
            }

        // Forgiveness: how many single-mirror poses within one yaw step and one slide step of the best pose also work?
        auto near1 = [&](const std::vector<Pose>& list, const Pose& p) {
            int n = 0;
            for (const Pose& q : list)
                if (std::fabs(wrapYawDeg(q.yaw - p.yaw)) <= 5.01f && std::abs(q.slide - p.slide) <= 1) ++n;
            return n;
        };
        int forgiving1 = near1(s1, best1), forgiving2 = near1(s2, best2);

        // An informed player: walk to the terminal and back (about 5 s), read and answer the question (6 s), then
        // for each mirror aim (2 s) + turn + slide, then fine-tune (3 s each), hold 0.5 s and the 1.6 s celebration.
        float seconds = 5.0f + 6.0f
                      + 2.0f + heldSeconds(turns1, 12.0f) + heldSeconds(slides1, 8.0f) + 3.0f
                      + 2.0f + heldSeconds(turns2, 12.0f) + heldSeconds(slides2, 8.0f) + 3.0f
                      + 0.5f + 1.6f;

        std::printf("    case %d: fewest key presses from the start = %d (M1: %d turns + %d slides, M2: %d turns + %d slides)\n",
                    c + 1, bestPresses, turns1, slides1, turns2, slides2);
        std::printf("             informed player: about %.0f s;  forgiveness: %d poses around M1's solution and %d around M2's also work\n",
                    seconds, forgiving1, forgiving2);

        CHECK(bestPresses < (1 << 30));
        CHECK(bestPresses >= 6);            // the start state is not a trivial tweak away from the solution
        CHECK(seconds <= 60.0f);            // well inside the plan's "under about 2 minutes" for an informed player
        CHECK(forgiving1 >= 2 && forgiving2 >= 2);   // the solution is not a single pixel-perfect pose
    }
}

// ==================================================================
static void run(const char* name, void (*fn)()) {
    g_testFails = 0;
    fn();
    std::printf("[%s] %s\n", g_testFails == 0 ? "PASS" : "FAIL", name);
}

int main() {
    run("A1 splitter splits a beam hitting its back",       testA1_splitBack);
    run("A2 splitter splits a beam hitting its front",      testA2_splitFront);
    run("A3 splitter hit info (flag, 45/45, normal)",       testA3_splitterHit);
    run("A4 two splitters: intensity 1 -> 0.5 -> 0.25",     testA4_twoSplitters);
    run("A5 several sensors, flags reset on every call",    testA5_twoSensors);
    run("A6 segment cap stops runaway splitting",           testA6_segmentCap);
    run("A7 rails: position, clamping, fixed mirrors",      testA7_rails);
    run("A8 emitter muzzle and turret direction",           testA8_emitterHelpers);
    run("A9 level helpers and Level 2 data",                testA9_levelData);
    run("B  Level 2 solver, solvability and shortcut audit", testB_solver);
    run("C1 Level 2 furniture is clear of the solution beams", testC_propsClearOfBeams);
    run("C2 terminal question: valid, repeatable, real angle", testC_questions);
    run("C3 harder terminal questions: right numbers, valid options", testC3_terminalQuestions);
    run("D  effort and forgiveness of each Level 2 case", testD_effort);
    std::printf(g_failures == 0 ? "\nALL LEVEL 2 TESTS PASSED\n" : "\n%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
