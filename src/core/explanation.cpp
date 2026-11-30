// explanation.cpp - see explanation.h.
#include "explanation.h"
#include "question.h"           // LASER_POWER_MW, incidenceAtSplitterDeg
#include <cmath>
#include <cstdio>

Explanation makeExplanation(const Level& level, int levelNumber, int caseIndex, const std::vector<Mirror>& mirrors,
                            const std::vector<MirrorHit>& hits) {
    Explanation ex;
    const bool hasCases = caseIndex >= 0 && !level.cases.empty();

    if (hasCases) ex.title = "CASE " + std::to_string(caseIndex + 1) + " OF " + std::to_string(level.cases.size()) + " CLEARED";
    else          ex.title = "LEVEL " + std::to_string(levelNumber) + " SOLVED";

    // One row per mirror, in the order the beam first met it.
    std::vector<int> seen;
    int plainCount = 0;
    for (const MirrorHit& h : hits) {
        if (h.mirror < 0 || h.mirror >= (int)mirrors.size()) continue;
        bool again = false;
        for (int s : seen) if (s == h.mirror) again = true;
        if (again) continue;
        seen.push_back(h.mirror);

        const Mirror& m = mirrors[h.mirror];
        ExplainMirror row;
        row.splitter = h.splitter;
        row.name = h.splitter ? std::string("Beam splitter") : "Mirror " + std::to_string(++plainCount);
        row.yawDeg = m.yawDeg;
        row.onRail = m.hasRail();
        row.slideStep = m.slideStep;
        row.slideSteps = m.slideSteps;
        if (m.hasRail()) row.railMetres = length(m.pos - m.railA);
        row.incidenceDeg = h.incidenceDeg;
        row.reflectionDeg = h.reflectionDeg;
        row.beamTurnDeg = 180.0f - 2.0f * h.incidenceDeg;
        ex.mirrors.push_back(row);
    }

    // The law of reflection, with the numbers of the first mirror in the list.
    ex.theory = "THE LAW OF REFLECTION: the beam leaves a mirror at the same angle it arrived. Both angles are measured "
                "from the normal, the line that sticks straight out of the mirror. A mirror turned by x turns the reflected beam by 2x.";
    char buf[420];
    if (!ex.mirrors.empty()) {
        const ExplainMirror& r = ex.mirrors[0];
        std::snprintf(buf, sizeof(buf), " In your solution the %s met the beam at %.0f deg and sent it away at %.0f deg, so it turned the beam by 180 - 2 x %.0f = %.0f deg.",
                      r.splitter ? "beam splitter" : "first mirror", r.incidenceDeg, r.reflectionDeg, r.incidenceDeg, r.beamTurnDeg);
        ex.theory += buf;
    }

    // The case-specific idea (matches the terminal question of the case), or a note for plain levels.
    if (!hasCases) {
        ex.note = "Other mirror settings can also work. What matters is that every mirror obeys the law of reflection and the last beam lands on the sensor. Try finding a different solution!";
        return ex;
    }
    const int i = incidenceAtSplitterDeg(level, caseIndex);
    switch (level.cases[caseIndex].questionType) {
    case QuestionType::BeamAngle:
        std::snprintf(buf, sizeof(buf), "At the beam splitter the laser arrived at %d deg from the normal. The reflected beam leaves %d deg on the other side, so the two beams are 2 x %d = %d deg apart. Periscopes and LiDAR scanners use this.",
                      i, i, i, 2 * i);
        ex.note = buf;
        break;
    case QuestionType::HalfAngle: {
        float base = level.cases[0].emitterAimYawDeg;
        for (const LevelCase& c : level.cases) if (std::fabs(c.emitterAimYawDeg) < std::fabs(base)) base = c.emitterAimYawDeg;
        float swing = std::fabs(level.cases[caseIndex].emitterAimYawDeg - base);
        std::snprintf(buf, sizeof(buf), "The laser aim swung by %.0f deg from the straight case. Because a mirror turns the reflected beam by twice its own turn, the mirrors only needed to turn by about %.0f deg to follow it. Solar trackers work the same way.",
                      swing, swing / 2.0f);
        ex.note = buf;
        break;
    }
    case QuestionType::CascadedPower:
        std::snprintf(buf, sizeof(buf), "Every 50/50 split halves the power: the laser's %.0f mW became %.1f mW in each branch, and a second split would leave %.1f mW. Fibre networks share light this way.",
                      LASER_POWER_MW, LASER_POWER_MW / 2.0f, LASER_POWER_MW / 4.0f);
        ex.note = buf;
        break;
    default:
        ex.note = "The beam splitter sends half of the light each way, so each node receives half of the laser's power.";
        break;
    }
    return ex;
}
