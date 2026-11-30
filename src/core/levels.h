// levels.h - level data (data-driven: adding a level = adding data in levels.cpp).
#pragma once
#include "types.h"
#include <string>
#include <vector>

// The state of one movable mirror: its angle and, for a rail mirror, its position on the rail.
struct MirrorPose {
    float yawDeg = 0;
    int   slideStep = 0;
};

// Level 2 is played as several CASES in the same room. In each case the emitter turret points in a
// different direction and the mirrors start in a different (unsolved) state.
// Which question the terminal asks in a case (see question.h). Reflection = the plain law of reflection.
enum class QuestionType { Reflection = 0, BeamAngle = 1, HalfAngle = 2, CascadedPower = 3 };

struct LevelCase {
    QuestionType questionType = QuestionType::Reflection;   // one type per case, bound to the case's data
    float emitterAimYawDeg = 0;           // turret aim: beam direction (cos a, 0, sin a)
    std::vector<MirrorPose> start;        // one entry per mirror of the level (a fixed splitter's entry is ignored)
    std::vector<MirrorPose> solution;     // a pose set that lights every sensor
};

struct Level {
    std::string name;
    std::string hint;

    Vec3  spawnPos;                       // player eye position at start
    float spawnYawDeg = 0;                // 0 = looking north (-Z), +90 = east

    Room    room;
    Emitter emitter;
    bool    networkLab = false;           // dress the room as a network lab (Level 2): racks, cable trays, optical table
    bool    turret = false;               // true = a freestanding turret that swings between aims (Level 2),
                                          // false = a fixed emitter on the wall (Level 1)
    std::vector<Sensor> sensors;         // Level 1: one sensor. Level 2: Node A and Node B.

    // Terminal for the reflection question (Level 2): walk within terminalRadius and press T.
    bool  hasTerminal = false;
    Vec3  terminalPos;
    float terminalRadius = 1.8f;

    std::vector<Mirror> mirrors;          // yawDeg here = the START yaw (a rail mirror: also its start slide)
    std::vector<float>  solutionYawDeg;   // Level 1: one per mirror, a yaw set that solves the level
    std::vector<LevelCase> cases;         // empty = a plain one-case level (Level 1); Level 2 has 3 cases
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

// Level 2 "Recalibration" (the second entry of allLevels()).
const Level& level2();

// Number of cases of a level (1 for a level without cases).
int caseCount(const Level& level);

// The emitter for case c (its direction follows the case's turret aim; Level 1 has just level.emitter).
Emitter caseEmitter(const Level& level, int caseIndex);

// The mirrors of a level in the state of case c: either at the case's START poses or at its
// SOLUTION poses. For a level without cases: the level's own mirrors (or, with solution = true,
// turned to solutionYawDeg).
std::vector<Mirror> caseMirrors(const Level& level, int caseIndex, bool solution);

// Boxes the PLAYER cannot walk through: obstacles, each mirror with its stand
// (a 0.8 x 0.8 m box around its centre), and the door panel until it is
// almost fully open (openAmount > 0.9), and the lab furniture.
std::vector<Box> playerBlockers(const Level& level, const std::vector<Mirror>& mirrors, float doorOpenAmount);

// Boxes that block the laser right now: the level's obstacles, the tall furniture that
// blocks it (props with blocksLaser), and the door panel while the door is still closed.
std::vector<Box> laserBlockers(const Level& level, bool doorClosed);
