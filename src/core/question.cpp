// question.cpp - the reflection question for the Level 2 terminal. See question.h.
#include "question.h"
#include "effects.h"          // hash01: repeatable pseudo-random numbers
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

bool validOption(int value, int incidence) { return value >= 1 && value <= 179 && value != incidence; }

void addUnique(std::vector<int>& list, int value, int incidence) {
    if (!validOption(value, incidence)) return;
    if (std::find(list.begin(), list.end(), value) != list.end()) return;
    list.push_back(value);
}

} // namespace

ReflectionQuestion makeReflectionQuestion(int i, int seed) {
    // Believable wrong answers: someone who forgets the law might answer with the complement (90 - i),
    // double the angle (2 i), half of it, or the supplement (180 - i).
    std::vector<int> pool;
    addUnique(pool, 90 - i, i);
    addUnique(pool, 2 * i, i);
    addUnique(pool, (i + 1) / 2, i);                    // half, rounded
    addUnique(pool, 180 - i, i);
    // Some angles leave fewer than two candidates (for example 90 degrees): top up with nearby values.
    for (int d = 10; (int)pool.size() < 2 && d < 90; d += 10) {
        addUnique(pool, i + d, i);
        addUnique(pool, i - d, i);
    }

    // Pick two of them, starting at a seeded position in the pool.
    unsigned int start = (unsigned int)(hash01((unsigned int)(seed * 977 + i)) * (float)pool.size());
    int wrongA = pool[start % pool.size()];
    int wrongB = pool[(start + 1) % pool.size()];

    ReflectionQuestion q;
    q.incidenceDeg = i;
    q.correctIndex = (int)(hash01((unsigned int)(seed * 31 + 7)) * 3.0f);     // 0, 1 or 2
    int wrongs[2] = { wrongA, wrongB };
    int w = 0;
    for (int k = 0; k < 3; ++k)
        q.options[k] = (k == q.correctIndex) ? i : wrongs[w++];
    return q;
}

int incidenceAtSplitterDeg(const Level& level, int caseIndex) {
    for (const Mirror& m : level.mirrors) {
        if (m.kind != MirrorKind::Splitter) continue;
        Vec3 d = caseEmitter(level, caseIndex).dir;                   // beam direction of this case
        Vec2 n = mirrorNormalXZ(m.yawDeg);
        float c = std::fabs(d.x * n.x + d.z * n.y);                   // |d . n| (the splitter works from both sides)
        return (int)std::lround(degrees(std::acos(clampf(c, 0.0f, 1.0f))));
    }
    return 0;
}

// ---------------------------------------------------------------------------------------------------
// Harder questions (PHYSICS_UPGRADE.md). All values are in hundredths of the unit, so 2.5 mW is 250.

namespace {

// Rounds a real value to hundredths.
int hundredths(float value) { return (int)std::lround(value * 100.0f); }

// Collects wrong answers: positive, different from the right answer and from each other.
struct Wrongs {
    int answer;
    std::vector<int> list;
    void add(float value) {
        int v = hundredths(value);
        if (v <= 0 || v == answer) return;
        if (std::find(list.begin(), list.end(), v) != list.end()) return;
        list.push_back(v);
    }
};

// Picks two wrong answers (starting at a seeded place in the list) and a seeded place for the right one.
// This is the same pattern as makeReflectionQuestion, so the same case always gives the same question.
void fillOptions(TerminalQuestion& q, int answer, Wrongs& w, int seed) {
    // Never fewer than two wrong answers: top up with multiples of the answer.
    for (int k = 2; (int)w.list.size() < 2; ++k) w.add((float)(answer * (k + 1)) / 100.0f);
    unsigned int start = (unsigned int)(hash01((unsigned int)(seed * 977 + answer)) * (float)w.list.size());
    int wrongs[2] = { w.list[start % w.list.size()], w.list[(start + 1) % w.list.size()] };
    q.correctIndex = (int)(hash01((unsigned int)(seed * 31 + 7)) * 3.0f);     // 0, 1 or 2
    int next = 0;
    for (int k = 0; k < 3; ++k) q.options[k] = (k == q.correctIndex) ? answer : wrongs[next++];

    // All three options are written with the same number of decimals: as few as possible.
    q.decimals = 0;
    for (int k = 0; k < 3; ++k) {
        if (q.options[k] % 100 != 0) q.decimals = std::max(q.decimals, (q.options[k] % 10 != 0) ? 2 : 1);
    }
}

} // namespace

std::string formatQuestionValue(int h, int decimals) {
    char buf[32];
    if (decimals <= 0)      std::snprintf(buf, sizeof(buf), "%d", h / 100);
    else if (decimals == 1) std::snprintf(buf, sizeof(buf), "%d.%d", h / 100, (h % 100) / 10);
    else                    std::snprintf(buf, sizeof(buf), "%d.%02d", h / 100, h % 100);
    return buf;
}

TerminalQuestion makeTerminalQuestion(const Level& level, int caseIndex, int seed) {
    TerminalQuestion q;
    const int i = incidenceAtSplitterDeg(level, caseIndex);          // angle from the splitter's normal
    q.incidenceDeg = i;
    q.unit = "deg";
    const QuestionType type = (caseIndex >= 0 && caseIndex < (int)level.cases.size())
                                  ? level.cases[caseIndex].questionType : QuestionType::Reflection;
    q.type = type;
    char buf[400];

    if (type == QuestionType::BeamAngle) {
        // Type 1: surface angle s = 90 - i; the incoming and reflected beams are 2 i apart.
        const int s = 90 - i;
        std::snprintf(buf, sizeof(buf),
            "The laser meets the splitter at %d deg to its SURFACE. What is the angle between the incoming beam and the reflected beam?", s);
        q.text = buf;
        q.hint = "Angles are measured from the normal, not the surface. The incoming and reflected beams are 2 x i apart.";
        q.fact = "Periscopes and LiDAR scanners use this: a mirror at a known tilt redirects light by a known angle.";
        Wrongs w{ hundredths((float)(2 * i)), {} };
        w.add((float)s); w.add((float)i); w.add((float)(2 * s)); w.add((float)(180 - 2 * i)); w.add((float)(90 + i));
        fillOptions(q, w.answer, w, seed);
    } else if (type == QuestionType::HalfAngle) {
        // Type 2: a mirror turned by x turns the reflected beam by 2x, so keeping the beam on the same node after the
        // laser aim swings by a needs a mirror turn of a / 2. `a` is measured from the case that aims straight (aim 0).
        float baseAim = level.cases.empty() ? 0.0f : level.cases[0].emitterAimYawDeg;
        for (const LevelCase& c : level.cases)
            if (std::fabs(c.emitterAimYawDeg) < std::fabs(baseAim)) baseAim = c.emitterAimYawDeg;
        const float a = std::fabs(level.cases[caseIndex].emitterAimYawDeg - baseAim);
        std::snprintf(buf, sizeof(buf),
            "The laser aim has swung by %s deg from its original direction. By how many degrees must a mirror turn to keep the reflected beam on the same node?",
            formatQuestionValue(hundredths(a), (hundredths(a) % 100 != 0) ? 1 : 0).c_str());
        q.text = buf;
        q.hint = "Turn a mirror by x and the reflected beam turns by 2x, so the mirror only needs half the change.";
        q.fact = "Solar mirror trackers (heliostats) turn only half the sun's movement to keep light on the receiver.";
        Wrongs w{ hundredths(a / 2.0f), {} };
        w.add(a); w.add(2.0f * a); w.add(a / 4.0f);
        fillOptions(q, w.answer, w, seed);
    } else if (type == QuestionType::CascadedPower) {
        // Type 3: two 50/50 splits in a row leave a quarter of the power.
        q.unit = "mW";
        std::snprintf(buf, sizeof(buf),
            "The laser emits %s mW and the splitter is 50/50. A second 50/50 splitter is added in Node A's branch, feeding two receivers. How much power reaches each of those two receivers?",
            formatQuestionValue(hundredths(LASER_POWER_MW), 0).c_str());
        q.text = buf;
        q.hint = "Each 50/50 splitter halves the power. Two splits leave a quarter.";
        q.fact = "Fibre networks split signals this way. Every split divides the power, which limits how many receivers one laser can serve.";
        const float P = LASER_POWER_MW;
        Wrongs w{ hundredths(P / 4.0f), {} };
        w.add(P / 2.0f); w.add(P / 8.0f); w.add(3.0f * P / 4.0f);
        fillOptions(q, w.answer, w, seed);
    } else {
        // The plain law of reflection (the original question; used when a case has no special type).
        std::snprintf(buf, sizeof(buf), "The beam hits the splitter at %d degrees to its normal. What is the angle of reflection?", i);
        q.text = buf;
        q.hint = "Not quite. The angle of reflection equals the angle of incidence.";
        q.fact = "The law of reflection: the beam leaves at the same angle it arrived, measured from the normal.";
        ReflectionQuestion r = makeReflectionQuestion(i < 1 ? 1 : i, seed);
        q.correctIndex = r.correctIndex;
        for (int k = 0; k < 3; ++k) q.options[k] = r.options[k] * 100;
    }
    return q;
}
