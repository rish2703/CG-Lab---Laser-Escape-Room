// game.h - the game state machine (no OpenGL, so it is unit tested). PLAN.md section 9.7.
//
//   Title --startGame--> Playing --sensor hit--> Solved --0.8 s--> DoorOpening --2 s--> DoorOpen
//   DoorOpen / DoorOpening --player walks into the exit zone--> next level (Playing)
//                                                          or --> LevelComplete (after the last level)
//   LevelComplete --restartAll--> Playing (level 1)
//
// "Solved" is LATCHED: once the beam has reached the sensor the level stays solved,
// even if a mirror is turned away afterwards.
#pragma once
#include "core/levels.h"
#include "core/laser.h"
#include "core/effects.h"
#include <vector>

enum class GameState { Title, Playing, Solved, DoorOpening, DoorOpen, LevelComplete };

// Things that happened during one update() call (for console logs now, sounds later).
struct GameEvents {
    bool solved        = false;   // the sensor was hit for the first time
    bool doorOpening   = false;   // the door just started to slide
    bool levelLoaded   = false;   // a (next) level was loaded: put the player at the spawn point
    bool levelComplete = false;   // the last level was finished
};

class Game {
public:
    static constexpr float SOLVED_DELAY = 0.8f;   // seconds between "sensor hit" and the door starting to open
    static constexpr float DOOR_TIME    = 2.0f;   // seconds the door and the room light take

    static constexpr float TURRET_SPEED = 40.0f;  // degrees per second the turret swings towards its target

    Game();                                       // starts in the Title state, level 1 loaded

    // ---- commands
    void startGame();                             // Title -> Playing, level 1
    // Starts any level directly in the Playing state (development switch --level2, and tests).
    // After it, finishing the level leads to the ending (it is not part of the play order).
    void startTestLevel(const Level& level);
    // Picks a case of a level with cases: the mirrors go to the case's start poses and the turret
    // starts swinging towards the case's aim (snapTurret = jump there at once).
    void selectCase(int caseIndex, bool snapTurret = false);
    // Moves a rail mirror deltaSteps along its rail. False if the mirror has no rail, the end of the
    // rail is reached, the game is not running, or the new position would overlap the player, an
    // obstacle, furniture or another mirror.
    bool slideMirror(int index, int deltaSteps);
    void resetLevel();                            // R: mirrors, sensor, door and light back to the start
    void restartAll();                            // after the ending: back to level 1
    void togglePause();                           // only while a level is being played
    // Turns a mirror by deltaDeg (wrapped into (-180, 180]). False if not allowed right now
    // (a beam splitter is fixed and cannot be turned).
    bool turnMirror(int index, float deltaDeg);
    // Call once per frame. playerXZ = player position on the floor (x, z).
    GameEvents update(float dt, Vec2 playerXZ);

    // ---- queries
    GameState state() const            { return state_; }
    bool interactive() const;                     // a level is being played (Playing .. DoorOpen)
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
    int   caseIndex() const            { return caseIndex_; }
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
    void retrace();                               // run traceLaser on the current mirrors
    void finishLevel(GameEvents& ev);             // next level, or the ending

    GameState state_ = GameState::Title;
    int   levelIndex_ = 0;
    const Level* level_ = nullptr;
    std::vector<Mirror> mirrors_;
    Emitter emitter_;                             // working copy: a turret changes its direction
    float aimYawDeg_ = 0.0f, targetAimYawDeg_ = 0.0f;
    int   caseIndex_ = 0;
    Vec2  playerXZ_;                              // last known player position (for the slide check)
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
