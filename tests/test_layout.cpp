// test_layout.cpp - the furniture must never wall the player off from what matters.
// The floor is cut into 5 cm cells. A cell is walkable if a player circle centred there touches no solid
// box and stays inside the room. A flood fill (breadth-first search) from the spawn point then shows which
// cells the player can reach on foot. For every level we check that
//   - the spawn point itself is walkable,
//   - the terminal can be used (a reachable cell within its use radius) even with the door CLOSED,
//   - the exit zone can be reached once the door is open,
//   - every mirror has a reachable cell close enough to aim at it,
//   - almost all of the free floor is reachable (no hidden pockets),
// with the rail mirrors at every combination of "both ends of their rails" (the worst cases for blocking).
// These checks use the real player radius (0.3 m). A second, INFORMATION-ONLY pass uses a player 10 % wider
// (radius 0.33 m instead of 0.30 m) to report tight squeezes: places that are passable but uncomfortable.
#include "core/levels.h"
#include "core/collision.h"
#include <cstdio>
#include <queue>
#include <string>
#include <vector>

static int g_failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("    CHECK FAILED (line %d): %s\n", __LINE__, #cond); \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

static const int   N    = 200;               // 200 x 200 cells of 0.05 m cover the 10 x 10 m room
static const float CELL = 0.05f;

static Vec2 cellCentre(int i, int j) { return { -5.0f + (i + 0.5f) * CELL, -5.0f + (j + 0.5f) * CELL }; }

struct Reach {
    std::vector<char> free, reached;
    int freeCount = 0, reachedCount = 0;
};

static Reach flood(const Level& L, const std::vector<Box>& blockers, float radius) {
    Reach r;
    r.free.assign(N * N, 0);
    r.reached.assign(N * N, 0);
    for (int j = 0; j < N; ++j)
        for (int i = 0; i < N; ++i) {
            Vec2 c = cellCentre(i, j);
            bool ok = c.x >= L.room.bounds.min.x + radius && c.x <= L.room.bounds.max.x - radius &&
                      c.y >= L.room.bounds.min.z + radius && c.y <= L.room.bounds.max.z - radius;
            for (size_t b = 0; ok && b < blockers.size(); ++b)
                if (circleOverlapsBox(c, radius, toXZ(blockers[b].min), toXZ(blockers[b].max))) ok = false;
            r.free[j * N + i] = ok;
            if (ok) ++r.freeCount;
        }
    int si = (int)((L.spawnPos.x + 5.0f) / CELL), sj = (int)((L.spawnPos.z + 5.0f) / CELL);
    if (si < 0 || sj < 0 || si >= N || sj >= N || !r.free[sj * N + si]) return r;       // spawn blocked
    std::queue<int> q;
    q.push(sj * N + si);
    r.reached[sj * N + si] = 1;
    while (!q.empty()) {
        int k = q.front(); q.pop();
        ++r.reachedCount;
        int i = k % N, j = k / N;
        const int di[4] = { 1, -1, 0, 0 }, dj[4] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; ++d) {
            int ni = i + di[d], nj = j + dj[d];
            if (ni < 0 || nj < 0 || ni >= N || nj >= N) continue;
            int nk = nj * N + ni;
            if (r.free[nk] && !r.reached[nk]) { r.reached[nk] = 1; q.push(nk); }
        }
    }
    return r;
}

// Is some reachable cell within `radius` of the point (x, z)?
static bool reachableWithin(const Reach& r, float x, float z, float radius) {
    for (int j = 0; j < N; ++j)
        for (int i = 0; i < N; ++i)
            if (r.reached[j * N + i]) {
                Vec2 c = cellCentre(i, j);
                if (length(c - Vec2{ x, z }) <= radius) return true;
            }
    return false;
}

// Everything that has to be reachable for one mirror set-up. Returns "" if fine, else what failed.
static std::string problems(const Level& L, const std::vector<Mirror>& mirrors, float playerRadius, float* fractionOut) {
    std::string bad;
    Reach closed = flood(L, playerBlockers(L, mirrors, 0.0f), playerRadius);            // door closed: spawn, terminal
    if (closed.reachedCount == 0) return "the spawn point is blocked";
    if (L.hasTerminal && !reachableWithin(closed, L.terminalPos.x, L.terminalPos.z, L.terminalRadius))
        bad += "terminal unreachable; ";
    Reach open = flood(L, playerBlockers(L, mirrors, 1.0f), playerRadius);              // door open: exit, mirrors
    Vec3 e = (L.exitZone.min + L.exitZone.max) * 0.5f;
    if (!reachableWithin(open, e.x, e.z, 0.15f)) bad += "exit unreachable; ";
    for (size_t i = 0; i < mirrors.size(); ++i)
        if (!reachableWithin(open, mirrors[i].pos.x, mirrors[i].pos.z, 2.0f)) bad += "a mirror cannot be reached; ";
    float fraction = open.freeCount ? (float)open.reachedCount / (float)open.freeCount : 0.0f;
    if (fractionOut) *fractionOut = fraction;
    if (fraction < 0.97f) bad += "hidden pockets in the floor; ";
    return bad;
}

int main() {
    for (const Level& L : allLevels()) {
        // Mirror set-ups to test: the level as it is, or (rail mirrors) every combination of both ends.
        std::vector<int> railIdx;
        for (int i = 0; i < (int)L.mirrors.size(); ++i) if (L.mirrors[i].hasRail()) railIdx.push_back(i);
        const int combos = 1 << (int)railIdx.size();

        int tight = 0;
        std::string tightWhat;
        for (int combo = 0; combo < combos; ++combo) {
            std::vector<Mirror> mirrors = L.mirrors;
            for (size_t k = 0; k < railIdx.size(); ++k)
                setSlideStep(mirrors[railIdx[k]], (combo >> k) & 1 ? mirrors[railIdx[k]].slideSteps : 0);

            // The real thing: a player of radius 0.3 m.
            float fraction = 0.0f;
            std::string bad = problems(L, mirrors, 0.30f, &fraction);
            if (!bad.empty()) std::printf("    level '%s' (set-up %d): %s\n", L.name.c_str(), combo, bad.c_str());
            CHECK(bad.empty());

            // Information only: would a player 10 % wider (0.66 m instead of 0.6 m) still get everywhere?
            // If not, some passage leaves less than about 6 cm of slack: a tight squeeze.
            std::string wide = problems(L, mirrors, 0.33f, nullptr);
            if (!wide.empty()) { ++tight; tightWhat = wide; }
        }
        std::printf("    level '%s': %d mirror set-up(s) checked with the real player\n", L.name.c_str(), combos);
        if (tight > 0)
            std::printf("    info: level '%s' has a tight squeeze: with a 10 %% wider player (0.66 m instead of 0.6 m) it fails in %d of %d set-ups (%s)\n",
                        L.name.c_str(), tight, combos, tightWhat.c_str());
    }
    std::printf(g_failures == 0 ? "ALL LAYOUT TESTS PASSED\n" : "%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
