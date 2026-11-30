// explanation.h - the "what just happened" window shown after a level or a Level 2 case is solved
// (pure logic, no OpenGL). Players can solve the puzzles by trial and error, so this explains the physics
// with the REAL numbers of the solution they just built: the angle of every mirror, where it stands on its
// rail, and the angles at which the beam hit it and left it.
#pragma once
#include "levels.h"
#include "types.h"
#include <string>
#include <vector>

// One mirror (or the beam splitter) that the beam touched in the solution.
struct ExplainMirror {
    std::string name;               // "Mirror 1", "Mirror 2", "Beam splitter"
    bool  splitter = false;
    float yawDeg = 0;               // how the mirror is turned
    bool  onRail = false;
    int   slideStep = 0, slideSteps = 0;
    float railMetres = 0;           // distance from the start of the rail
    float incidenceDeg = 0;         // angle the beam arrived at, from the mirror's normal
    float reflectionDeg = 0;        // angle the beam left at, from the same normal
    float beamTurnDeg = 0;          // how much the beam's direction changed: 180 - 2 x incidence
};

struct Explanation {
    std::string title;                     // "LEVEL 1 SOLVED" / "CASE 2 OF 3 CLEARED"
    std::vector<ExplainMirror> mirrors;    // in the order the beam met them
    std::string theory;                    // the law of reflection with this solution's numbers
    std::string note;                      // case-specific idea (half-angle rule, power split, ...) or "other solutions exist"
};

// Builds the explanation from the mirrors and beam hits at the moment of the solve. `caseIndex` is -1 for a
// level without cases (Level 1). `levelNumber` is shown in the title of a level without cases.
Explanation makeExplanation(const Level& level, int levelNumber, int caseIndex, const std::vector<Mirror>& mirrors,
                            const std::vector<MirrorHit>& hits);
