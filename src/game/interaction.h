// interaction.h - aiming at mirrors and turning them (no OpenGL, unit tested).
#pragma once
#include "core/collision.h"
#include <vector>

// Which mirror is under the crosshair? Casts the ray eye + t*dir and returns the
// index of the NEAREST mirror hit within maxDist metres, or -1.
// `occluders` are boxes that hide things behind them (pillar, alcove walls,
// closed door): a mirror behind one cannot be targeted. dir must be unit length.
int findTargetedMirror(Vec3 eye, Vec3 dir,
                       const std::vector<Mirror>& mirrors,
                       const std::vector<Box>& occluders,
                       float maxDist = 3.0f);

// Turns "key is held" into repeated steps: the key press itself gives the first
// step (handled by the caller); after INITIAL_DELAY seconds, one more step every
// 1/12 s while the key stays down. Frame-rate independent.
struct HoldRepeat {
    static constexpr float INITIAL_DELAY = 0.25f;           // seconds before repeating starts
    static constexpr float INTERVAL      = 1.0f / 12.0f;    // about 12 steps per second (the default)

    bool  held  = false;
    float timer = 0.0f;                                     // negative during the initial delay
    float interval = INTERVAL;                              // seconds per repeat (sliding uses 1/8)

    void press() { held = true; timer = -INITIAL_DELAY; }

    // Call every frame. Returns how many EXTRA steps to apply this frame.
    int update(bool keyDown, float dt) {
        if (!keyDown) { held = false; return 0; }
        if (!held) return 0;                                // not started by a press event
        timer += dt;
        int steps = 0;
        while (timer >= interval) { timer -= interval; ++steps; }
        return steps;
    }
};
