// game.h - the game state machine (no OpenGL, so it is unit tested). PLAN.md section 9.7 and LEVEL2_PLAN.md.
//
// Level 1 (one puzzle):
//   Title --startGame--> Playing --sensor hit--> Solved --0.8 s--> DoorOpening --2 s--> DoorOpen
//   DoorOpen / DoorOpening --player walks into the exit zone--> next level, or LevelComplete (after the last)
//
// Level 2 (three CASES in one room; the turret aims differently in each):
//   CaseIntro (mirrors reset, turret swings, laser OFF)
//      --T at the terminal--> Question (overlay) --correct answer--> Playing (laser ON, "align")
//      --both nodes lit for 0.5 s without a break--> CaseClear (chime, short pause) --> next case: CaseIntro
//   after the third case: Solved --> Explain --> DoorOpening --> DoorOpen --> exit --> LevelComplete (as in Level 1)
//
// Explain: after a solve (Level 1, the last Level 2 case) and after each other Level 2 case (following CaseClear)
// the game stops on a window that explains the physics with the numbers of the player's own solution.
// Enter or a right click (dismissExplanation) continues: the door opens, or the next case starts with its mirrors reset.
//
// "Solved" is LATCHED: once a level is solved it stays solved, even if a mirror is turned away afterwards.
#pragma once
#include "core/levels.h"
#include "core/laser.h"
#include "core/effects.h"
#include "core/question.h"
#include "core/explanation.h"
#include <vector>

enum class GameState { Title, Playing, Solved, DoorOpening, DoorOpen, LevelComplete,
                       CaseIntro, Question, CaseClear, Explain };

// Things that happened during one update() call (for console logs and sounds).
struct GameEvents {
    bool solved        = false;   // the level was solved (Level 1: the sensor was hit; Level 2: the last case was cleared)
    bool doorOpening   = false;   // the door just started to slide
    bool levelLoaded   = false;   // a (next) level was loaded: put the player at the spawn point
    bool levelComplete = false;   // the last level was finished
    bool caseCleared   = false;   // a case (not the last one) was cleared
    bool caseStarted   = false;   // the next case begins (turret swings, laser off, terminal waits)
};

class Game {
public:
    static constexpr float SOLVED_DELAY    = 0.8f;   // seconds between "solved" and the door starting to open
    static constexpr float DOOR_TIME       = 2.0f;   // seconds the door and the room light take
    static constexpr float TURRET_SPEED    = 40.0f;  // degrees per second the turret swings towards its target
    static constexpr float HOLD_TIME       = 0.5f;   // both nodes must stay lit this long to clear a case
    static constexpr float CASE_CLEAR_TIME = 1.6f;   // seconds of celebration before the next case starts

    Game();                                       // starts in the Title state, level 1 loaded

    // ---- commands
    void startGame(int levelIndex = 0);           // Title -> play that level (0 = Level 1, 1 = Level 2)
    void returnToTitle();                         // back to the title screen (Level 1 shown behind it)
    // Starts any level directly (tests, and levels outside the play order). Finishing it leads to the ending.
    void startTestLevel(const Level& level);
    // Picks a case of a level with cases: the mirrors go to the case's start poses, the laser goes off and the
    // turret starts swinging towards the case's aim (snapTurret = jump there at once).
    void selectCase(int caseIndex, bool snapTurret = false);
    // Moves a rail mirror deltaSteps along its rail. False if the mirror has no rail, the end of the
    // rail is reached, mirrors cannot be adjusted right now, or the new position would overlap the
    // player, an obstacle, furniture or another mirror.
    bool slideMirror(int index, int deltaSteps);
    // Turns a mirror by deltaDeg (wrapped into (-180, 180]). False if not allowed right now
    // (a beam splitter is fixed and cannot be turned).
    bool turnMirror(int index, float deltaDeg);
    // Terminal (Level 2): T. Opens the question if the player is near the terminal and the laser is off.
    bool openTerminal();
    void closeTerminal();                         // leave the question without answering
    // Answers the open question with option 0, 1 or 2. Returns 1 = correct (the laser powers on),
    // 0 = wrong (retry, no penalty), -1 = no question is open.
    int  answerQuestion(int optionIndex);
    // Explain window: continue. True if a window was open. The door starts to open (final) or the next case begins.
    bool dismissExplanation();
    // R: Level 1 and Level 2 after the final solve start over; during a Level 2 case the CURRENT case's
    // mirrors go back to their start poses (an answered question stays answered).
    void resetLevel();
    void restartAll();                            // back to level 1
    void togglePause();                           // only while a level is being played
    // Call once per frame. playerXZ = player position on the floor (x, z).
    GameEvents update(float dt, Vec2 playerXZ);

    // ---- queries
    GameState state() const            { return state_; }
    bool interactive() const;                     // a level is being played (not the title or the ending)
    bool canAdjustMirrors() const;                // turning and sliding are allowed right now
    bool paused() const                { return paused_; }
    const Level& level() const         { return *level_; }
    int  levelIndex() const            { return levelIndex_; }
    const std::vector<Mirror>& mirrors() const { return mirrors_; }
    const Door& door() const           { return door_; }
    float doorOpenAmount() const       { return door_.openAmount; }
    bool  solved() const               { return solved_; }          // latched
    bool  sensorHitNow() const         { return sensorLive_; }      // the beam touches EVERY sensor this frame
    const std::vector<Sensor>& sensors() const { return sensors_; } // the level's sensors with this frame's hit flags
    float roomLight() const;                      // 0 (dark) .. 1 (fully on)
    float worldTime() const            { return worldTime_; }       // seconds; stops while paused
    // The emitter as it is NOW (for a turret: pointing in its current aim) and the turret angles.
    const Emitter& emitter() const     { return emitter_; }
    bool  hasTurret() const            { return level_->turret; }
    float turretAimDeg() const         { return aimYawDeg_; }       // current direction (cos a, 0, sin a)
    float turretTargetDeg() const      { return targetAimYawDeg_; } // where it is swinging to
    // Cases (Level 2): which one, how many, and how long both nodes have been lit without a break.
    int   caseIndex() const            { return caseIndex_; }
    int   caseTotal() const            { return caseCount(*level_); }
    float holdProgress() const;                   // 0..1 of HOLD_TIME
    // Laser and terminal: the laser is OFF in a Level 2 case until the question is answered.
    bool  laserOn() const;
    bool  terminalNearby() const;                 // the player can press T now
    const TerminalQuestion& question() const { return question_; }
    // The real-world line shown for a few seconds after a correct answer (empty when there is nothing to show).
    const std::string& realWorldFact() const { return factTime_ > 0.0f ? fact_ : empty_; }
    const Explanation& explanation() const { return explanation_; }   // what the Explain window shows
    bool  wrongAnswerShown() const     { return wrong_; }           // the last answer was wrong
    // Flashlight brightness multiplier (0..1): stutters for ~1.4 s after a level starts or is
    // reset (unstable emergency power), then stays at 1. Always 1 on the title screen.
    float flashlightPower() const;
    const std::vector<LaserSegment>& beam() const { return segments_; }
    const std::vector<MirrorHit>& hits() const    { return hits_; }
    // True once after every level load: the caller must move the player to level().spawnPos.
    bool takeSpawnRequest();

private:
    void loadLevel(int index);                    // data-driven: any level in allLevels()
    void loadLevelData(const Level* level, int index);   // index -1 = a level outside the play order
    bool canPlaceMirror(int index, Vec3 newPos) const;   // slide check: no overlap with anything solid
    void retrace();                               // run traceLaser on the current mirrors (or clear it if the laser is off)
    void finishLevel(GameEvents& ev);             // next level, or the ending

    GameState state_ = GameState::Title;
    int   levelIndex_ = 0;
    const Level* level_ = nullptr;
    std::vector<Mirror> mirrors_;
    Emitter emitter_;                             // working copy: a turret changes its direction
    float aimYawDeg_ = 0.0f, targetAimYawDeg_ = 0.0f;
    int   caseIndex_ = 0;
    float litTime_ = 0.0f;                        // seconds both nodes have been lit without a break
    Explanation explanation_;                     // snapshot of the solution at the moment of the solve
    bool  explainFinal_ = false;                  // the open Explain window leads to the door (true) or the next case (false)
    bool  pendingDoorEvent_ = false, pendingCaseEvent_ = false;   // events caused by dismissExplanation
    TerminalQuestion question_;
    std::string fact_;
    std::string empty_;
    float       factTime_ = 0.0f;       // seconds left to show fact_
    bool  wrong_ = false;
    Vec2  playerXZ_;                              // last known player position (slide check, terminal)
    Door  door_;
    bool  solved_ = false;
    bool  sensorLive_ = false;
    std::vector<Sensor> sensors_;                 // copy of the level's sensors; hit flags set by retrace()
    bool  paused_ = false;
    bool  spawnRequested_ = false;
    float stateTime_ = 0.0f;                      // seconds spent in the current state
    float roomProgress_ = 0.0f;                   // 0..1, drives the room light fade
    float worldTime_ = 0.0f;
    float levelClock_ = 0.0f;                     // seconds since the level started (stops while paused)
    std::vector<LaserSegment> segments_;
    std::vector<MirrorHit>    hits_;
};
