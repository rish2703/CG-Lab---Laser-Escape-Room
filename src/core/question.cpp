// question.cpp - the reflection question for the Level 2 terminal. See question.h.
#include "question.h"
#include "effects.h"          // hash01: repeatable pseudo-random numbers
#include <algorithm>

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
