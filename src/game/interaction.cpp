// interaction.cpp - mirror targeting. See interaction.h.
#include "game/interaction.h"
#include <limits>

int findTargetedMirror(Vec3 eye, Vec3 dir,
                       const std::vector<Mirror>& mirrors,
                       const std::vector<Box>& occluders,
                       float maxDist) {
    // Nearest thing that would block the view (3D, so low furniture does not hide a mirror).
    float nearestBlock = std::numeric_limits<float>::infinity();
    for (const Box& b : occluders) {
        float tIn, tOut;
        if (rayBox3D(eye, dir, b.min, b.max, tIn, tOut) && tOut > 0.0f && tIn > 0.0f && tIn < nearestBlock)
            nearestBlock = tIn;
    }

    int   best  = -1;
    float bestT = maxDist;                                   // only hits closer than this count
    for (int i = 0; i < (int)mirrors.size(); ++i) {
        float t;
        if (rayMirror(eye, dir, mirrors[i], t) && t <= bestT && t < nearestBlock) {
            best = i;
            bestT = t;
        }
    }
    return best;
}
