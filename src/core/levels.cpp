// levels.cpp - level data. Values from PLAN.md section 10.
// Room: x, z in [-5, 5], 3 m high. Laser height y = 1.2.
// The unit test (tests/test_laser.cpp, test 8) checks that every level is
// solved by its solution yaws and is NOT already solved at its start yaws.
#include "levels.h"

static Level makeLevel1() {
    Level L;
    L.name = "Backup line";
    L.hint = "The pillar blocks the laser. Aim at a mirror and rotate it (Q / E) "
             "to send the beam around the pillar.";

    L.spawnPos    = { 2.0f, 1.6f, 0.0f };
    L.spawnYawDeg = -90.0f;                                   // looking west

    L.room.bounds = { { -5.0f, 0.0f, -5.0f }, { 5.0f, 3.0f, 5.0f } };

    // Emitter on the west wall, shooting east along z = 3.
    L.emitter = { { -4.9f, 1.2f, 3.0f }, { 1.0f, 0.0f, 0.0f } };

    // Sensor on the east wall at z = -3.
    Sensor sensor;
    sensor.pos    = { 4.9f, 1.2f, -3.0f };
    sensor.radius = 0.4f;
    L.sensors.push_back(sensor);

    // Solution path: emitter -> A (turn to -Z) -> B (turn to +X) -> sensor.
    //   A at yaw -135: n = (sin, cos)(-135) = (-0.707, -0.707): +X reflects to -Z
    //   B at yaw  45:  n = (0.707, 0.707):                     -Z reflects to +X
    Mirror A; A.pos = { -2.5f, 1.2f,  3.0f }; A.yawDeg =  30.0f;
    Mirror B; B.pos = { -2.5f, 1.2f, -3.0f }; B.yawDeg = -30.0f;
    L.mirrors        = { A, B };
    L.solutionYawDeg = { -135.0f, 45.0f };
    // Known and accepted for Level 1: mirror A alone at about -160 degrees sends the beam in a
    // diagonal that passes south of the pillar straight into the sensor, so mirror B is not needed.
    // New levels must NOT have this (requireAllMirrors stays true and the audit test checks it).
    L.requireAllMirrors = false;

    // Pillar in the middle of the straight path (z = 3). PLAN.md has it 1 m deep (z 2.5..3.5); it is 0.6 m deep
    // here (z 2.7..3.3) so the gap to the alcove walls (z = 4.0) is 0.7 m: a 0.6 m wide player can walk
    // straight to the exit instead of squeezing past the corners (found by tests/test_layout.cpp).
    L.obstacles.push_back({ { -0.5f, 0.0f, 2.7f }, { 0.5f, 3.0f, 3.3f } });

    // Exit alcove on the south wall: two thin side walls + the door panel.
    L.obstacles.push_back({ { -1.1f, 0.0f, 4.0f }, { -1.0f, 3.0f, 5.0f } });   // west side wall
    L.obstacles.push_back({ {  1.0f, 0.0f, 4.0f }, {  1.1f, 3.0f, 5.0f } });   // east side wall
    L.door.closedBox = { { -1.0f, 0.0f, 4.0f }, { 1.0f, 2.4f, 4.1f } };      // 2.4 m tall door
    L.exitZone       = { { -0.6f, 0.0f, 4.3f }, { 0.6f, 3.0f, 4.9f } };

    // Lab furniture, all clear of the beam corridors (z = 3 west of the pillar,
    // x = -2.5 between the mirrors, z = -3 east of mirror B). Test 10 checks this.
    //   desk + monitor, north-east against the north wall
    L.props.push_back({ PropKind::Desk,  { { 2.9f, 0.0f, -4.9f }, { 4.6f, 0.77f, -4.1f } } });
    //   crates, south-west corner (one small crate stacked on the first)
    L.props.push_back({ PropKind::Crate, { { -4.9f, 0.0f, 3.9f }, { -4.0f, 0.9f, 4.8f } } });
    L.props.push_back({ PropKind::Crate, { { -3.9f, 0.0f, 4.1f }, { -3.2f, 0.7f, 4.8f } } });
    L.props.push_back({ PropKind::Crate, { { -4.8f, 0.9f, 4.0f }, { -4.2f, 1.4f, 4.6f } } });
    //   control panel with the warning beacon, south wall next to the door
    L.props.push_back({ PropKind::ControlPanel, { { 1.5f, 0.0f, 4.55f }, { 2.6f, 1.3f, 5.0f } } });

    return L;
}

static Level makeLevel2();                         // defined below

// The play order: Level 1, then Level 2.
const std::vector<Level>& allLevels() {
    static const std::vector<Level> levels = { makeLevel1(), makeLevel2() };
    return levels;
}

// ---------------------------------------------------------------------------------------------
// Level 2 "Recalibration" (LEVEL2_PLAN.md section 2). One lab room, three cases: in each case the
// emitter turret points in a different direction and the player re-aligns the equipment so that
// the beam splitter's two beams light Node A and Node B together.
// Beam direction a = (cos a, 0, sin a): 0 = east, positive turns towards +Z (south).
static Level makeLevel2() {
    Level L;
    L.name = "Recalibration";
    L.hint = "The emitter has drifted. Power the laser at the terminal, then slide and turn "
             "the two mirrors so both nodes light up.";

    L.spawnPos    = { 2.6f, 1.6f, 2.4f };
    L.spawnYawDeg = -45.0f;                                   // looking north-west, into the room
    L.networkLab  = true;

    L.room.bounds = { { -5.0f, 0.0f, -5.0f }, { 5.0f, 3.0f, 5.0f } };

    // Freestanding turret on a pedestal; the beam starts 0.5 m in front of its centre.
    L.emitter        = { { -3.2f, 1.2f, 0.0f }, { 1.0f, 0.0f, 0.0f } };
    L.emitter.muzzle = 0.5f;
    L.turret         = true;
    // The pedestal the turret stands on: solid for the player (it is below beam height, so the
    // beam ignores it). The turret drawing code draws it.
    L.props.push_back({ PropKind::TurretBase, { { -3.5f, 0.0f, -0.3f }, { -2.9f, 1.0f, 0.3f } } });

    // Node A on the north wall, Node B on the west wall (generous radius 0.45).
    Sensor nodeA; nodeA.pos = { 1.5f, 1.2f, -4.9f };  nodeA.radius = 0.45f;
    Sensor nodeB; nodeB.pos = { -4.9f, 1.2f, -3.0f }; nodeB.radius = 0.45f;
    L.sensors = { nodeA, nodeB };

    // Mirror 0: the beam splitter (fixed, two-sided). Mirror 1 (M1) lights Node A, mirror 2 (M2)
    // lights Node B. Both slide along a rail (20 steps) and rotate.
    Mirror splitter;
    splitter.kind = MirrorKind::Splitter; splitter.pos = { -1.0f, 1.2f, 0.0f };
    splitter.yawDeg = 45.0f; splitter.width = 1.6f;

    Mirror m1;                                                // rail along z at x = 1.5
    m1.width = 1.6f;
    m1.railA = { 1.5f, 1.2f, -1.4f }; m1.railB = { 1.5f, 1.2f, 1.4f }; m1.slideSteps = 20;

    Mirror m2;                                                // rail along x at z = -3
    m2.width = 1.2f;
    m2.railA = { -3.0f, 1.2f, -3.0f }; m2.railB = { 0.0f, 1.2f, -3.0f }; m2.slideSteps = 20;

    L.mirrors = { splitter, m1, m2 };

    // Three pre-tested cases. Turret aims 0, +10 and -10 degrees (at least 10 degrees apart, so the
    // solutions really differ). Poses are { yaw, slideStep } per mirror; the splitter never moves.
    // The solutions below are checked by tests/test_level2.cpp, which also searches all alternatives.
    LevelCase c1, c2, c3;
    c1.emitterAimYawDeg = 0.0f;
    c1.questionType = QuestionType::BeamAngle;
    c1.start    = { {  45.0f, 0 }, { -90.0f,  5 }, { -90.0f, 15 } };
    c1.solution = { {  45.0f, 0 }, { -135.0f, 10 }, { -45.0f, 13 } };

    c2.emitterAimYawDeg = 10.0f;
    c2.questionType = QuestionType::HalfAngle;
    c2.start    = { {  45.0f, 0 }, { -110.0f, 12 }, { -20.0f,  4 } };
    c2.solution = { {  45.0f, 0 }, { -140.0f, 16 }, { -40.0f,  7 } };

    c3.emitterAimYawDeg = -10.0f;
    c3.questionType = QuestionType::CascadedPower;
    c3.start    = { {  45.0f, 0 }, { -160.0f,  8 }, { -70.0f, 16 } };
    c3.solution = { {  45.0f, 0 }, { -130.0f,  4 }, { -50.0f, 19 } };
    L.cases = { c1, c2, c3 };

    // Terminal in the south-west: walk within 1.8 m of its centre and press T. It is a solid console.
    L.hasTerminal = true;
    L.terminalPos = { -4.2f, 0.0f, 3.6f };
    L.terminalRadius = 1.8f;
    L.props.push_back({ PropKind::Terminal, { { -4.7f, 0.0f, 3.3f }, { -3.7f, 1.1f, 3.9f } } });

    // ---- Network lab furniture (LEVEL2_PLAN.md section 3). All of it keeps clear of the beam corridors:
    //      beam 1 z in [-1, 1] for x in [-3, 2];  beam 2 x in [-2.2, 0.2] for z in [-3, 0];
    //      M1's beam x in [1, 2] for z in [-5, 0];  M2's beam along z = -3 for x in [-5, -1].
    //      Test C1 in tests/test_level2.cpp and the solver in test B check this with the props in place.
    // Six server racks in a row along the east wall (2.1 m tall, they also stop the beam).
    const float rackZ[6] = { -3.0f, -2.2f, -1.4f, -0.6f, 0.2f, 1.0f };
    for (int i = 0; i < 6; ++i)
        L.props.push_back({ PropKind::ServerRack, { { 4.0f, 0.0f, rackZ[i] }, { 4.9f, 2.1f, rackZ[i] + 0.75f } }, true });
    // Workbench with monitors along the west wall (monitors stand on it, so it also stops the beam).
    L.props.push_back({ PropKind::Workbench, { { -4.9f, 0.0f, -2.2f }, { -4.2f, 0.9f, 0.8f } }, true });
    // Long optical table in the south-east corner (the beam is never near it).
    L.props.push_back({ PropKind::OpticalTable, { { 2.4f, 0.0f, 3.6f }, { 4.8f, 0.85f, 4.5f } } });
    // Status panel with the warning beacon next to the door (same prop as Level 1, on the other side).
    L.props.push_back({ PropKind::ControlPanel, { { -2.6f, 0.0f, 4.55f }, { -1.5f, 1.3f, 5.0f } } });

    // Exit alcove on the south wall, same pattern as Level 1.
    L.obstacles.push_back({ { -1.1f, 0.0f, 4.0f }, { -1.0f, 3.0f, 5.0f } });   // west side wall
    L.obstacles.push_back({ {  1.0f, 0.0f, 4.0f }, {  1.1f, 3.0f, 5.0f } });   // east side wall
    L.door.closedBox = { { -1.0f, 0.0f, 4.0f }, { 1.0f, 2.4f, 4.1f } };
    L.exitZone       = { { -0.6f, 0.0f, 4.3f }, { 0.6f, 3.0f, 4.9f } };

    // The first case's start state is the level's own mirror state.
    for (int i = 0; i < (int)L.mirrors.size(); ++i) {
        L.mirrors[i].yawDeg = L.cases[0].start[i].yawDeg;
        setSlideStep(L.mirrors[i], L.cases[0].start[i].slideStep);
    }
    L.mirrors[0].yawDeg = 45.0f;                                // the splitter keeps its yaw
    return L;
}

const Level& level2() { return allLevels()[1]; }

int caseCount(const Level& level) {
    return level.cases.empty() ? 1 : (int)level.cases.size();
}

Emitter caseEmitter(const Level& level, int caseIndex) {
    Emitter e = level.emitter;
    if (!level.cases.empty()) {
        int c = caseIndex < 0 ? 0 : (caseIndex >= (int)level.cases.size() ? (int)level.cases.size() - 1 : caseIndex);
        e.dir = beamDirFromYawDeg(level.cases[c].emitterAimYawDeg);
    }
    return e;
}

std::vector<Mirror> caseMirrors(const Level& level, int caseIndex, bool solution) {
    std::vector<Mirror> mirrors = level.mirrors;
    if (level.cases.empty()) {                                  // plain level (Level 1)
        if (solution)
            for (size_t i = 0; i < mirrors.size() && i < level.solutionYawDeg.size(); ++i)
                mirrors[i].yawDeg = level.solutionYawDeg[i];
        return mirrors;
    }
    int c = caseIndex < 0 ? 0 : (caseIndex >= (int)level.cases.size() ? (int)level.cases.size() - 1 : caseIndex);
    const std::vector<MirrorPose>& poses = solution ? level.cases[c].solution : level.cases[c].start;
    for (size_t i = 0; i < mirrors.size() && i < poses.size(); ++i) {
        if (mirrors[i].kind == MirrorKind::Splitter) continue;  // the splitter never moves
        mirrors[i].yawDeg = poses[i].yawDeg;
        setSlideStep(mirrors[i], poses[i].slideStep);
    }
    return mirrors;
}

std::vector<Box> playerBlockers(const Level& level, const std::vector<Mirror>& mirrors, float doorOpenAmount) {
    std::vector<Box> boxes = level.obstacles;
    if (doorOpenAmount <= 0.9f) boxes.push_back(level.door.closedBox);
    for (const Prop& p : level.props) boxes.push_back(p.box);
    for (const Mirror& m : mirrors) {
        // The mirror turns, but its stand is a fixed 0.8 x 0.8 m footprint.
        boxes.push_back({ { m.pos.x - 0.4f, 0.0f, m.pos.z - 0.4f },
                          { m.pos.x + 0.4f, 3.0f, m.pos.z + 0.4f } });
    }
    return boxes;
}

std::vector<Box> laserBlockers(const Level& level, bool doorClosed) {
    std::vector<Box> boxes = level.obstacles;
    for (const Prop& p : level.props) if (p.blocksLaser) boxes.push_back(p.box);   // racks, the workbench
    if (doorClosed) boxes.push_back(level.door.closedBox);
    return boxes;
}
