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
    L.sensor.pos    = { 4.9f, 1.2f, -3.0f };
    L.sensor.radius = 0.4f;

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

    // Pillar in the middle of the straight path (z = 3).
    L.obstacles.push_back({ { -0.5f, 0.0f, 2.5f }, { 0.5f, 3.0f, 3.5f } });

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

const std::vector<Level>& allLevels() {
    static const std::vector<Level> levels = { makeLevel1() };
    return levels;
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
    if (doorClosed) boxes.push_back(level.door.closedBox);
    return boxes;
}
