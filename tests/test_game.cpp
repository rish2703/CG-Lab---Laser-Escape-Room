// test_game.cpp - the game state machine: solving, latching, door, exit, pause, reset.
#include "game/game.h"
#include <cstdio>

static int g_failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("CHECK FAILED (line %d): %s\n", __LINE__, #cond);    \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

static bool near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) < eps; }
static const Vec2 FAR_AWAY = { 2.0f, 0.0f };      // the spawn area, nowhere near the exit

// Turn the mirrors in 5 degree steps until they show the level's solution angles.
static void setSolution(Game& g) {
    for (int i = 0; i < (int)g.mirrors().size(); ++i) {
        float target = g.level().solutionYawDeg[i];
        for (int guard = 0; guard < 80 && !near(g.mirrors()[i].yawDeg, target); ++guard) {
            float diff = wrapYawDeg(target - g.mirrors()[i].yawDeg);
            g.turnMirror(i, diff > 0 ? 5.0f : -5.0f);
        }
    }
}

// Runs update() until the state is `wanted` (or gives up). Returns true if it got there.
static bool runUntil(Game& g, GameState wanted, Vec2 player = FAR_AWAY) {
    for (int i = 0; i < 400 && g.state() != wanted; ++i) g.update(0.05f, player);
    return g.state() == wanted;
}

int main() {
    // ---- starts on the title screen and nothing happens there
    Game g;
    CHECK(g.state() == GameState::Title);
    CHECK(!g.interactive());
    CHECK(!g.turnMirror(0, 5.0f));                     // cannot turn mirrors on the title screen
    g.update(0.05f, FAR_AWAY);
    CHECK(g.state() == GameState::Title);
    CHECK(g.takeSpawnRequest());                       // the player must be placed at the spawn point
    CHECK(!g.takeSpawnRequest());                      // ...only once

    // ---- start: level 1 is not solved at the start
    g.startGame();
    CHECK(g.state() == GameState::Playing);
    CHECK(g.takeSpawnRequest());
    g.update(0.05f, FAR_AWAY);
    CHECK(g.state() == GameState::Playing);
    CHECK(!g.solved() && !g.sensorHitNow());
    CHECK(near(g.doorOpenAmount(), 0.0f) && near(g.roomLight(), 0.0f));
    CHECK(!g.beam().empty());                          // the laser is traced

    // ---- turning a mirror
    CHECK(g.turnMirror(0, 5.0f));
    CHECK(near(g.mirrors()[0].yawDeg, 35.0f));
    CHECK(!g.turnMirror(7, 5.0f));                     // no such mirror
    g.resetLevel();
    CHECK(near(g.mirrors()[0].yawDeg, 30.0f));         // reset puts the start angle back

    // ---- solving: Playing -> Solved (latched) -> DoorOpening -> DoorOpen
    setSolution(g);
    GameEvents ev = g.update(0.05f, FAR_AWAY);
    CHECK(ev.solved);
    CHECK(g.state() == GameState::Solved);
    CHECK(g.solved() && g.sensorHitNow());
    ev = g.update(0.05f, FAR_AWAY);
    CHECK(!ev.solved);                                 // the event fires only once

    // the solved state is latched: turning a mirror away does not undo it
    g.turnMirror(0, 5.0f);
    g.update(0.05f, FAR_AWAY);
    CHECK(g.solved());
    CHECK(!g.sensorHitNow());                          // the beam itself no longer reaches the sensor
    g.turnMirror(0, -5.0f);

    bool sawDoorOpening = false;
    for (int i = 0; i < 200 && g.state() != GameState::DoorOpen; ++i) {
        GameEvents e = g.update(0.05f, FAR_AWAY);
        if (e.doorOpening) sawDoorOpening = true;
    }
    CHECK(sawDoorOpening);
    CHECK(g.state() == GameState::DoorOpen);
    CHECK(near(g.doorOpenAmount(), 1.0f));
    CHECK(near(g.roomLight(), 1.0f));

    // ---- the door and light move smoothly and never go backwards
    {
        Game h; h.startGame(); setSolution(h);
        runUntil(h, GameState::DoorOpening);
        float lastDoor = 0, lastLight = 0;
        bool ok = true;
        for (int i = 0; i < 60 && h.state() == GameState::DoorOpening; ++i) {
            h.update(0.05f, FAR_AWAY);
            if (h.doorOpenAmount() < lastDoor || h.roomLight() < lastLight) ok = false;
            lastDoor = h.doorOpenAmount(); lastLight = h.roomLight();
        }
        CHECK(ok);
    }

    // ---- the exit: walking into the exit zone only counts once the door is opening/open
    {
        Game h; h.startGame();
        Vec2 inExit = { 0.0f, 4.6f };                  // inside x [-0.6, 0.6], z [4.3, 4.9]
        h.update(0.05f, inExit);
        CHECK(h.state() == GameState::Playing);        // unsolved: nothing happens
        setSolution(h);
        h.update(0.05f, inExit);
        CHECK(h.state() == GameState::Solved);         // solved but the door has not moved yet
    }
    ev = g.update(0.05f, { 0.0f, 4.6f });              // g is in DoorOpen: walk into the exit
    CHECK(ev.levelComplete);
    CHECK(g.state() == GameState::LevelComplete);      // level 1 is the last level
    CHECK(!g.interactive());
    CHECK(near(g.roomLight(), 1.0f));                  // the room stays lit on the ending screen
    CHECK(!g.turnMirror(0, 5.0f));

    // ---- restart after the ending
    g.restartAll();
    CHECK(g.state() == GameState::Playing);
    CHECK(g.levelIndex() == 0);
    CHECK(!g.solved() && near(g.doorOpenAmount(), 0.0f) && near(g.roomLight(), 0.0f));
    CHECK(g.takeSpawnRequest());

    // ---- pause freezes everything, including the clock; reset works from pause
    {
        Game h; h.startGame(); setSolution(h);
        h.update(0.05f, FAR_AWAY);                     // Solved
        runUntil(h, GameState::DoorOpening);
        h.update(0.5f, FAR_AWAY);
        float door = h.doorOpenAmount(), clock = h.worldTime();
        CHECK(door > 0.0f && door < 1.0f);

        h.togglePause();
        CHECK(h.paused());
        for (int i = 0; i < 20; ++i) h.update(0.05f, FAR_AWAY);
        CHECK(near(h.doorOpenAmount(), door));         // door did not move
        CHECK(near(h.worldTime(), clock));             // animations stop
        CHECK(!h.turnMirror(0, 5.0f));                 // no mirror turning while paused

        h.togglePause();
        CHECK(!h.paused());
        h.update(0.05f, FAR_AWAY);
        CHECK(h.doorOpenAmount() > door);              // and it carries on

        h.togglePause();
        h.resetLevel();                                // R while paused: back to a fresh level 1
        CHECK(!h.paused() && h.state() == GameState::Playing && near(h.doorOpenAmount(), 0.0f));
    }

    // ---- start-up flicker: only after a level starts, stops after ~1.4 s, restarts on reset, frozen by pause
    {
        Game h;
        CHECK(near(h.flashlightPower(), 1.0f));            // title screen: steady
        h.startGame();
        float minP = 1.0f;
        for (int i = 0; i < 30; ++i) {                     // 1.5 s at 20 fps
            h.update(0.05f, FAR_AWAY);
            if (h.flashlightPower() < minP) minP = h.flashlightPower();
        }
        CHECK(minP < 0.5f);                                // it did flicker
        CHECK(near(h.flashlightPower(), 1.0f));            // and is steady afterwards

        h.resetLevel();                                    // R starts the flicker again
        float minAgain = 1.0f;
        for (int i = 0; i < 30; ++i) {
            h.update(0.05f, FAR_AWAY);
            if (h.flashlightPower() < minAgain) minAgain = h.flashlightPower();
        }
        CHECK(minAgain < 0.5f);

        h.resetLevel();
        h.update(0.1f, FAR_AWAY);
        h.togglePause();
        float frozen = h.flashlightPower();
        for (int i = 0; i < 40; ++i) h.update(0.05f, FAR_AWAY);
        CHECK(near(h.flashlightPower(), frozen));          // pausing freezes the flicker too
    }

    // ---- pausing on the title screen does nothing
    {
        Game h;
        h.togglePause();
        CHECK(!h.paused());
    }

    std::printf(g_failures == 0 ? "ALL GAME TESTS PASSED\n" : "%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
