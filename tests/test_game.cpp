// test_game.cpp - the game state machine: solving, latching, door, exit, pause, reset, and the Level 2 case flow
// (intro, terminal question, align, 0.5 s hold, case clear, next case).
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
static const Vec2 L2_AWAY  = { 3.5f, 3.5f };      // Level 2: far from the rails and the mirrors (Level 1's spawn is close to M1's rail)

static const Vec2 TERM_NEAR = { -3.4f, 3.0f };    // within 1.8 m of the Level 2 terminal at (-4.2, 3.6)

// Level 2: walks to the terminal, answers the question correctly (the laser powers on) and steps away again.
static void powerOn(Game& g) {
    g.update(0.05f, TERM_NEAR);
    CHECK(g.terminalNearby());
    CHECK(g.openTerminal());
    CHECK(g.answerQuestion(g.question().correctIndex) == 1);
    g.update(0.05f, L2_AWAY);
}

// Level 2: turns and slides the two movable mirrors to the solution poses of case c.
static void alignCase(Game& g, int c) {
    g.update(0.05f, L2_AWAY);                             // the player stands out of the way
    const LevelCase& lc = g.level().cases[c];
    for (int m = 1; m <= 2; ++m) {
        float target = lc.solution[m].yawDeg;
        for (int guard = 0; guard < 80 && !near(g.mirrors()[m].yawDeg, target); ++guard)
            g.turnMirror(m, wrapYawDeg(target - g.mirrors()[m].yawDeg) > 0 ? 5.0f : -5.0f);
        for (int guard = 0; guard < 40 && g.mirrors()[m].slideStep != lc.solution[m].slideStep; ++guard)
            g.slideMirror(m, g.mirrors()[m].slideStep < lc.solution[m].slideStep ? +1 : -1);
    }
}

// After a Level 2 case that is not the last: the celebration ends in the Explain window, Enter closes it.
static void leaveCaseClear(Game& g) {
    for (int i = 0; i < 80 && g.state() == GameState::CaseClear; ++i) g.update(0.05f, L2_AWAY);
    CHECK(g.state() == GameState::Explain);
    CHECK(g.dismissExplanation());
}

// After the last case (or Level 1): the short beat, then the Explain window; closing it lets the door open.
static void leaveSolved(Game& g, Vec2 player) {
    for (int i = 0; i < 40 && g.state() == GameState::Solved; ++i) g.update(0.05f, player);
    CHECK(g.state() == GameState::Explain);
    CHECK(g.dismissExplanation());
}

// Level 2 from the first case to the open door: terminal, align, hold, clear, next case, last case, door.
static void playLevel2ToDoorOpen(Game& g) {
    for (int c = 0; c < 3; ++c) {
        CHECK(g.state() == GameState::CaseIntro && !g.laserOn() && g.caseIndex() == c);
        for (int i = 0; i < 20; ++i) g.update(0.05f, L2_AWAY);                 // the turret finishes swinging
        powerOn(g);
        alignCase(g, c);
        for (int i = 0; i < 60 && g.state() == GameState::Playing; ++i) g.update(0.05f, L2_AWAY);
        if (c < 2) {
            CHECK(g.state() == GameState::CaseClear);
            leaveCaseClear(g);
        } else {
            CHECK(g.state() == GameState::Solved && g.solved());
            leaveSolved(g, L2_AWAY);
        }
    }
    for (int i = 0; i < 200 && g.state() != GameState::DoorOpen; ++i) g.update(0.05f, L2_AWAY);
    CHECK(g.state() == GameState::DoorOpen);
}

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
    for (int i = 0; i < 400 && g.state() != wanted; ++i) {
        if (g.state() == GameState::Explain && wanted != GameState::Explain) g.dismissExplanation();   // close the window
        g.update(0.05f, player);
    }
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
        if (g.state() == GameState::Explain) g.dismissExplanation();   // the door opens once the window is closed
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
    CHECK(ev.levelLoaded && !ev.levelComplete);        // finishing Level 1 leads on into Level 2
    CHECK(g.levelIndex() == 1 && g.state() == GameState::CaseIntro && !g.laserOn());
    CHECK(g.takeSpawnRequest());
    playLevel2ToDoorOpen(g);                           // all three cases, then the door
    ev = g.update(0.05f, { 0.0f, 4.6f });              // walk into Level 2's exit
    CHECK(ev.levelComplete);
    CHECK(g.state() == GameState::LevelComplete);      // Level 2 is the last level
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

    // ---- Level 2 as a test level: rails, fixed splitter, turret, cases, and solving with two nodes
    {
        Game h;
        h.startTestLevel(level2());
        CHECK(h.state() == GameState::CaseIntro && h.hasTurret() && h.caseIndex() == 0 && !h.laserOn());
        CHECK(near(h.turretAimDeg(), 0.0f));
        powerOn(h);
        CHECK(h.state() == GameState::Playing && h.laserOn());
        h.update(0.05f, L2_AWAY);
        CHECK(!h.solved());

        // the beam splitter is fixed; the other mirrors turn
        CHECK(!h.turnMirror(0, 5.0f));
        CHECK(near(h.mirrors()[0].yawDeg, 45.0f));
        CHECK(h.turnMirror(1, 5.0f) && near(h.mirrors()[1].yawDeg, -85.0f));

        // sliding: case 1 starts M1 at step 5 (z = -1.4 + 5 x 0.14 = -0.7)
        CHECK(near(h.mirrors()[1].pos.z, -0.7f));
        CHECK(h.slideMirror(1, +1) && near(h.mirrors()[1].pos.z, -0.56f) && h.mirrors()[1].slideStep == 6);
        CHECK(h.slideMirror(1, -1) && h.mirrors()[1].slideStep == 5);
        CHECK(near(h.mirrors()[1].pos.x, 1.5f));                          // it stays on its rail
        CHECK(!h.slideMirror(0, +1));                                     // the splitter has no rail
        CHECK(!h.slideMirror(9, +1));                                     // no such mirror
        // end of the rail: 15 more steps reach step 20, then no further movement
        int moved = 0;
        while (h.slideMirror(1, +1)) ++moved;
        CHECK(moved == 15 && h.mirrors()[1].slideStep == 20 && near(h.mirrors()[1].pos.z, 1.4f));
        while (h.slideMirror(1, -1)) {}
        CHECK(h.mirrors()[1].slideStep == 0 && near(h.mirrors()[1].pos.z, -1.4f));

        // a slide is refused if the new position would overlap the player
        for (int i = 0; i < 19; ++i) h.slideMirror(1, +1);                // step 19: z = 1.26
        CHECK(h.mirrors()[1].slideStep == 19);
        h.update(0.05f, { 1.5f, 1.7f });                                  // the player stands where step 20 would be
        CHECK(!h.slideMirror(1, +1) && h.mirrors()[1].slideStep == 19);
        h.update(0.05f, L2_AWAY);
        CHECK(h.slideMirror(1, +1) && h.mirrors()[1].slideStep == 20);    // and works once the player has moved

        // no sliding or turning while paused
        h.togglePause();
        CHECK(!h.slideMirror(1, -1) && !h.turnMirror(1, 5.0f));
        h.togglePause();

        // the turret swings at 40 degrees per second towards the next case's aim (+10), never past it
        h.selectCase(1);
        CHECK(h.caseIndex() == 1 && near(h.turretTargetDeg(), 10.0f) && near(h.turretAimDeg(), 0.0f));
        CHECK(near(h.mirrors()[1].yawDeg, -110.0f) && h.mirrors()[1].slideStep == 12);   // case 2 start poses
        float last = h.turretAimDeg();
        bool steady = true, reached = false;
        for (int i = 0; i < 10; ++i) {
            h.update(0.05f, L2_AWAY);                                    // 2 degrees per frame
            if (h.turretAimDeg() < last - 1e-4f || h.turretAimDeg() > 10.0f + 1e-4f) steady = false;
            if (i == 1) CHECK(near(h.turretAimDeg(), 4.0f, 1e-3f));
            last = h.turretAimDeg();
            if (near(last, 10.0f)) reached = true;
        }
        CHECK(steady && reached);
        powerOn(h);                                                       // (the laser is off in a new case until the question is answered)
        // the beam follows the turret: its first segment now points at +10 degrees
        Vec3 d = h.beam()[0].b - h.beam()[0].a;
        CHECK(near(degrees(std::atan2(d.z, d.x)), 10.0f, 0.1f));

        // case 3 is -10: from +10 the turret goes through 0 (the short way), 20 degrees take 0.5 s
        h.selectCase(2);
        bool throughZero = false;
        for (int i = 0; i < 12; ++i) { h.update(0.05f, L2_AWAY); if (std::fabs(h.turretAimDeg()) < 1.0f) throughZero = true; }
        CHECK(throughZero && near(h.turretAimDeg(), -10.0f));

        // snapping jumps at once; pausing freezes the turret
        h.selectCase(0, true);
        CHECK(near(h.turretAimDeg(), 0.0f));
        h.selectCase(1);
        h.togglePause();
        for (int i = 0; i < 20; ++i) h.update(0.05f, L2_AWAY);
        CHECK(near(h.turretAimDeg(), 0.0f));
        h.togglePause();

        // R restores the CURRENT case: mirrors back to its start poses, turret at its aim
        h.turnMirror(2, 10.0f);
        h.resetLevel();
        CHECK(h.caseIndex() == 1 && near(h.turretTargetDeg(), 10.0f));
        CHECK(near(h.mirrors()[2].yawDeg, -20.0f) && h.mirrors()[2].slideStep == 4);
    }
    {
        // a stand may not slide into the beam splitter's stand (custom rail through it for this test)
        Level custom = level2();
        custom.mirrors[1].railA = { -1.0f, 1.2f, -2.0f };
        custom.mirrors[1].railB = { -1.0f, 1.2f,  2.0f };
        custom.cases.clear();                                              // use the level's own mirror state
        setSlideStep(custom.mirrors[1], 4);                                // z = -1.2
        Game h;
        h.startTestLevel(custom);
        h.update(0.05f, L2_AWAY);
        int before = custom.mirrors[1].slideStep;
        while (h.slideMirror(1, +1)) {}
        CHECK(h.mirrors()[1].slideStep > before && h.mirrors()[1].slideStep < 20);
        CHECK(h.mirrors()[1].slideStep == 6);                              // step 7 would overlap the splitter's stand
    }
    {
        // a Level 2 case solved through the real game: both nodes must be lit together
        Game h;
        h.startTestLevel(level2());
        powerOn(h);
        h.update(0.05f, L2_AWAY);
        CHECK(!h.sensorHitNow());
        const LevelCase& c = level2().cases[0];
        for (int m = 1; m <= 2; ++m) {
            float target = c.solution[m].yawDeg;
            for (int guard = 0; guard < 80 && !near(h.mirrors()[m].yawDeg, target); ++guard)
                h.turnMirror(m, wrapYawDeg(target - h.mirrors()[m].yawDeg) > 0 ? 5.0f : -5.0f);
            while (h.mirrors()[m].slideStep != c.solution[m].slideStep)
                if (!h.slideMirror(m, h.mirrors()[m].slideStep < c.solution[m].slideStep ? +1 : -1)) break;
        }
        GameEvents e;
        for (int i = 0; i < 20 && !e.caseCleared; ++i) e = h.update(0.05f, L2_AWAY);    // both lit for 0.5 s clears the case
        CHECK(e.caseCleared && h.state() == GameState::CaseClear && !h.solved());       // not the last case: not "solved" yet
        CHECK(h.sensors().size() == 2 && h.sensors()[0].hit && h.sensors()[1].hit);
        // light only one node (turn M2 away): not solved
        Game g2;
        g2.startTestLevel(level2());
        powerOn(g2);
        for (int guard = 0; guard < 80 && !near(g2.mirrors()[1].yawDeg, c.solution[1].yawDeg); ++guard)
            g2.turnMirror(1, wrapYawDeg(c.solution[1].yawDeg - g2.mirrors()[1].yawDeg) > 0 ? 5.0f : -5.0f);
        while (g2.mirrors()[1].slideStep != c.solution[1].slideStep)
            if (!g2.slideMirror(1, g2.mirrors()[1].slideStep < c.solution[1].slideStep ? +1 : -1)) break;
        g2.update(0.05f, L2_AWAY);
        CHECK(g2.sensors()[0].hit && !g2.sensors()[1].hit && !g2.sensorHitNow() && !g2.solved() && g2.state() == GameState::Playing);   // only Node A
    }
    {
        // Level 1 is unaffected: no turret, no rails
        Game h; h.startGame();
        h.update(0.05f, L2_AWAY);
        CHECK(!h.hasTurret());
        CHECK(!h.slideMirror(0, +1) && !h.slideMirror(1, +1));
        CHECK(near(h.emitter().dir.x, 1.0f));
    }

    // ---- pausing on the title screen does nothing
    {
        Game h;
        h.togglePause();
        CHECK(!h.paused());
    }


    // ---- Level 2 flow: intro (laser off), terminal, question, align, 0.5 s hold, case clear, next case
    {
        Game h;
        h.startGame(1);
        CHECK(h.levelIndex() == 1 && h.state() == GameState::CaseIntro && h.caseTotal() == 3);
        CHECK(h.takeSpawnRequest());
        h.update(0.05f, L2_AWAY);

        // intro: the laser is OFF and nothing is lit, even when the mirrors are in their solution poses
        CHECK(!h.laserOn() && h.beam().empty() && !h.sensorHitNow() && !h.sensors()[0].hit && !h.sensors()[1].hit);
        alignCase(h, 0);
        for (int i = 0; i < 20; ++i) h.update(0.05f, L2_AWAY);
        CHECK(h.state() == GameState::CaseIntro && h.beam().empty() && near(h.holdProgress(), 0.0f));

        // the terminal works only near it, and only while the laser is off
        CHECK(!h.terminalNearby() && !h.openTerminal());                 // too far away
        h.update(0.05f, TERM_NEAR);
        CHECK(h.terminalNearby());
        CHECK(h.answerQuestion(0) == -1);                                // no question is open yet
        CHECK(h.openTerminal() && h.state() == GameState::Question);
        // while it is open: no mirror changes, no pause
        CHECK(!h.turnMirror(1, 5.0f) && !h.slideMirror(1, 1) && !h.canAdjustMirrors());
        h.togglePause();
        CHECK(!h.paused());
        // the question uses this case's REAL data: case 1 meets the splitter at 45 degrees, so the angle between
        // the incoming and the reflected beam (the right answer of the case 1 question) is 90 degrees
        const TerminalQuestion q = h.question();
        CHECK(q.incidenceDeg == 45 && q.type == QuestionType::BeamAngle && q.options[q.correctIndex] == 9000);
        // a wrong answer costs nothing: the question stays open
        CHECK(h.answerQuestion((q.correctIndex + 1) % 3) == 0);
        CHECK(h.state() == GameState::Question && h.wrongAnswerShown() && !h.laserOn());
        CHECK(h.answerQuestion(3) == -1 && h.answerQuestion(-1) == -1);  // not an option
        h.closeTerminal();                                               // leaving works, coming back works
        CHECK(h.state() == GameState::CaseIntro && !h.laserOn());
        CHECK(h.openTerminal() && !h.wrongAnswerShown());
        CHECK(h.answerQuestion(h.question().correctIndex) == 1);
        CHECK(h.state() == GameState::Playing && h.laserOn());
        h.update(0.05f, L2_AWAY);
        CHECK(!h.beam().empty());                                        // the beam is on now
        CHECK(!h.terminalNearby() && !h.openTerminal());                 // the terminal is used once per case

        // the mirrors were already aligned: both nodes stay lit and the hold bar fills up
        for (int i = 0; i < 3; ++i) h.update(0.05f, L2_AWAY);
        CHECK(near(h.holdProgress(), 0.4f, 0.01f) && h.state() == GameState::Playing);
        GameEvents e2;
        for (int i = 0; i < 20 && !e2.caseCleared; ++i) e2 = h.update(0.05f, L2_AWAY);
        CHECK(e2.caseCleared && h.state() == GameState::CaseClear && !h.solved());
        // the celebration: the nodes stay lit but the mirrors are locked
        CHECK(h.laserOn() && h.sensorHitNow() && !h.turnMirror(1, 5.0f) && !h.slideMirror(1, 1));
        GameEvents e3;
        for (int i = 0; i < 80 && h.state() != GameState::Explain; ++i) h.update(0.05f, L2_AWAY);
        CHECK(h.state() == GameState::Explain && h.dismissExplanation());   // close the explanation: the next case starts
        e3 = h.update(0.05f, L2_AWAY);
        CHECK(e3.caseStarted && h.state() == GameState::CaseIntro && h.caseIndex() == 1 && !h.laserOn());
        CHECK(near(h.turretTargetDeg(), 10.0f));                         // the turret swings to case 2
        CHECK(near(h.mirrors()[1].yawDeg, -110.0f) && h.mirrors()[1].slideStep == 12);   // case 2 start poses
        h.update(0.05f, TERM_NEAR);
        CHECK(h.openTerminal() && h.question().incidenceDeg == 35);      // and its own question
        CHECK(h.question().type == QuestionType::HalfAngle && h.question().options[h.question().correctIndex] == 500);   // 5 degrees
        h.closeTerminal();
    }
    {
        // a flicker pass does not count: both nodes must stay lit for 0.5 s WITHOUT a break
        Game h;
        h.startGame(1);
        for (int i = 0; i < 20; ++i) h.update(0.05f, L2_AWAY);
        powerOn(h);
        alignCase(h, 0);
        for (int i = 0; i < 6; ++i) h.update(0.05f, L2_AWAY);            // 0.3 s lit
        CHECK(h.state() == GameState::Playing && near(h.holdProgress(), 0.6f, 0.11f));
        h.turnMirror(1, 5.0f);                                           // the beam slips off Node A for a moment
        h.update(0.05f, L2_AWAY);
        CHECK(!h.sensorHitNow() && near(h.holdProgress(), 0.0f));        // the hold starts over
        h.turnMirror(1, -5.0f);
        for (int i = 0; i < 8; ++i) h.update(0.05f, L2_AWAY);            // 0.4 s: not enough yet
        CHECK(h.state() == GameState::Playing);
        for (int i = 0; i < 6 && h.state() == GameState::Playing; ++i) h.update(0.05f, L2_AWAY);
        CHECK(h.state() == GameState::CaseClear);
    }
    {
        // R during a case: the CURRENT case's mirrors go back, an answered question stays answered
        Game h;
        h.startGame(1);
        for (int i = 0; i < 20; ++i) h.update(0.05f, L2_AWAY);
        powerOn(h);
        h.turnMirror(1, 5.0f); h.slideMirror(2, 1);
        h.resetLevel();
        CHECK(h.state() == GameState::Playing && h.laserOn());
        CHECK(near(h.mirrors()[1].yawDeg, -90.0f) && h.mirrors()[1].slideStep == 5 && h.mirrors()[2].slideStep == 15);
        // R while the question is open closes it
        Game g2;
        g2.startGame(1);
        g2.update(0.05f, TERM_NEAR);
        CHECK(g2.openTerminal());
        g2.resetLevel();
        CHECK(g2.state() == GameState::CaseIntro && !g2.laserOn());
    }
    {
        // level select and the way back to the title screen
        Game h;
        h.startGame(5);  CHECK(h.levelIndex() == 1);                    // clamped to the last level
        h.startGame(-3); CHECK(h.levelIndex() == 0 && h.state() == GameState::Playing);
        h.startGame(1);  CHECK(h.levelIndex() == 1 && h.state() == GameState::CaseIntro);
        h.returnToTitle();
        CHECK(h.state() == GameState::Title && h.levelIndex() == 0 && !h.interactive() && h.laserOn());
        CHECK(h.takeSpawnRequest());
    }

    {
        // The explanation window (after a solve and after each Level 2 case that is not the last)
        Game h;
        h.startGame(0);
        setSolution(h);
        h.update(0.05f, FAR_AWAY);
        CHECK(h.state() == GameState::Solved);
        for (int i = 0; i < 30 && h.state() == GameState::Solved; ++i) h.update(0.05f, FAR_AWAY);
        CHECK(h.state() == GameState::Explain);
        const Explanation ex = h.explanation();
        CHECK(ex.title == "LEVEL 1 SOLVED" && ex.mirrors.size() == 2 && !ex.theory.empty() && !ex.note.empty());
        // the numbers shown are the real ones: the mirror angles of the solution and equal incidence / reflection angles
        CHECK(near(ex.mirrors[0].yawDeg, h.level().solutionYawDeg[0]) && near(ex.mirrors[1].yawDeg, h.level().solutionYawDeg[1]));
        for (const ExplainMirror& m : ex.mirrors) CHECK(near(m.incidenceDeg, m.reflectionDeg, 0.01f) && near(m.beamTurnDeg, 180.0f - 2.0f * m.incidenceDeg, 0.01f));
        // while the window is open nothing else happens: no door, no turning, no reset, no pause
        for (int i = 0; i < 100; ++i) h.update(0.05f, FAR_AWAY);
        CHECK(h.state() == GameState::Explain && near(h.doorOpenAmount(), 0.0f));
        CHECK(!h.turnMirror(0, 5.0f));
        h.togglePause(); CHECK(!h.paused());
        h.resetLevel();  CHECK(h.state() == GameState::Explain);
        // closing it lets the door open; a second close does nothing
        CHECK(h.dismissExplanation() && !h.dismissExplanation());
        GameEvents ev2 = h.update(0.05f, FAR_AWAY);
        CHECK(ev2.doorOpening && h.state() == GameState::DoorOpening);

        // Level 2: case 1 -> Explain (with the splitter, a rail mirror and the case idea) -> next case with the mirrors reset
        Game g2;
        g2.startGame(1);
        for (int i = 0; i < 20; ++i) g2.update(0.05f, L2_AWAY);
        powerOn(g2);
        alignCase(g2, 0);
        for (int i = 0; i < 60 && g2.state() == GameState::Playing; ++i) g2.update(0.05f, L2_AWAY);
        for (int i = 0; i < 80 && g2.state() == GameState::CaseClear; ++i) g2.update(0.05f, L2_AWAY);
        CHECK(g2.state() == GameState::Explain && g2.caseIndex() == 0);
        const Explanation e2 = g2.explanation();
        CHECK(e2.title == "CASE 1 OF 3 CLEARED" && e2.mirrors.size() >= 3);
        bool sawSplitter = false, sawRail = false;
        for (const ExplainMirror& m : e2.mirrors) { sawSplitter |= m.splitter; sawRail |= m.onRail && m.slideSteps > 0; }
        CHECK(sawSplitter && sawRail);
        CHECK(e2.note.find("90 deg") != std::string::npos);                 // the case 1 idea: beams 2 x 45 = 90 deg apart
        CHECK(near(g2.mirrors()[1].yawDeg, g2.level().cases[0].solution[1].yawDeg));   // the solved poses are still in place
        CHECK(g2.dismissExplanation());
        GameEvents ev3 = g2.update(0.05f, L2_AWAY);
        CHECK(ev3.caseStarted && g2.state() == GameState::CaseIntro && g2.caseIndex() == 1 && !g2.laserOn());
        CHECK(near(g2.mirrors()[1].yawDeg, -110.0f) && g2.mirrors()[1].slideStep == 12);      // case 2 start poses: reset
    }
    {
        // L2-5: three consecutive play-throughs of Level 2 on ONE Game object, each played differently.
        // Nothing may be left over from a previous run (case number, laser, solved flag, mirror poses).
        Game h;
        for (int run = 0; run < 3; ++run) {
            h.startGame(1);
            CHECK(h.levelIndex() == 1 && h.state() == GameState::CaseIntro);
            CHECK(h.caseIndex() == 0 && !h.laserOn() && !h.solved());
            CHECK(near(h.mirrors()[1].yawDeg, -90.0f) && h.mirrors()[1].slideStep == 5);   // case 1 start poses
            for (int i = 0; i < 20; ++i) h.update(0.05f, L2_AWAY);

            if (run == 1) {                                  // run 2: a wrong answer first, then R in the middle of case 1
                h.update(0.05f, TERM_NEAR);
                CHECK(h.openTerminal());
                const TerminalQuestion q = h.question();
                CHECK(h.answerQuestion((q.correctIndex + 1) % 3) == 0 && !h.laserOn());
                CHECK(h.answerQuestion(q.correctIndex) == 1);
                h.update(0.05f, L2_AWAY);
                h.turnMirror(1, 15.0f); h.slideMirror(2, -3);
                h.resetLevel();                              // only the current case is reset
                CHECK(h.state() == GameState::Playing && h.laserOn() && h.caseIndex() == 0);
                CHECK(near(h.mirrors()[1].yawDeg, -90.0f) && h.mirrors()[2].slideStep == 15);
                alignCase(h, 0);                             // the answer given earlier still counts
                for (int i = 0; i < 60 && h.state() == GameState::Playing; ++i) h.update(0.05f, L2_AWAY);
                CHECK(h.state() == GameState::CaseClear);
                leaveCaseClear(h);
                // cases 2 and 3 as usual
                for (int c = 1; c < 3; ++c) {
                    CHECK(h.state() == GameState::CaseIntro && h.caseIndex() == c);
                    for (int i = 0; i < 20; ++i) h.update(0.05f, L2_AWAY);
                    powerOn(h);
                    if (c == 2) { h.togglePause(); h.togglePause(); }      // pausing in the middle changes nothing
                    alignCase(h, c);
                    for (int i = 0; i < 60 && h.state() == GameState::Playing; ++i) h.update(0.05f, L2_AWAY);
                    if (c == 1) leaveCaseClear(h);
                }
                CHECK(h.state() == GameState::Solved);
                leaveSolved(h, L2_AWAY);
                for (int i = 0; i < 200 && h.state() != GameState::DoorOpen; ++i) h.update(0.05f, L2_AWAY);
                CHECK(h.state() == GameState::DoorOpen);
            } else {
                playLevel2ToDoorOpen(h);
            }

            GameEvents e = h.update(0.05f, { 0.0f, 4.6f });
            CHECK(e.levelComplete && h.state() == GameState::LevelComplete);
            h.returnToTitle();                               // the ending leads back to the title screen
            CHECK(h.state() == GameState::Title);
        }
    }

    std::printf(g_failures == 0 ? "ALL GAME TESTS PASSED\n" : "%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
