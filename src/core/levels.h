// levels.h - level data (data-driven: adding a level = adding data in levels.cpp).
#pragma once
#include "types.h"
#include <string>
#include <vector>

struct Level {
    std::string name;
    std::string hint;

    Vec3  spawnPos;                       // player eye position at start
    float spawnYawDeg = 0;                // 0 = looking north (-Z), +90 = east

    Room    room;
    Emitter emitter;
    Sensor  sensor;

    std::vector<Mirror> mirrors;          // yawDeg here = the START yaw
    std::vector<float>  solutionYawDeg;   // one per mirror: a yaw set that solves the level
    // true  = every angle combination that solves the level must use ALL mirrors (no shortcut with
    //         fewer mirrors). The "shortcut audit" test in tests/test_laser.cpp enforces this.
    // false = shortcuts are known and accepted for this level (Level 1 has one).
    bool requireAllMirrors = true;

    std::vector<Box> obstacles;           // pillars and alcove walls (block beam and player)
    std::vector<Prop> props;              // desk, crates, console (block the player only)
    Door door;                            // its closedBox blocks the beam while closed
    Box  exitZone;                        // walking into this finishes the level
};

// All levels, in play order.
const std::vector<Level>& allLevels();

// Boxes the PLAYER cannot walk through: obstacles, each mirror with its stand
// (a 0.8 x 0.8 m box around its centre), and the door panel until it is
// almost fully open (openAmount > 0.9), and the lab furniture.
std::vector<Box> playerBlockers(const Level& level, const std::vector<Mirror>& mirrors, float doorOpenAmount);

// Boxes that block the laser right now: the level's obstacles, plus the door
// panel while the door is still closed.
std::vector<Box> laserBlockers(const Level& level, bool doorClosed);
