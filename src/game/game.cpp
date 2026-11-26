// game.cpp - the game state machine. See game.h.
#include "game/game.h"

Game::Game() {
    loadLevel(0);
    state_ = GameState::Title;                    // show the title screen first
}

void Game::loadLevel(int index) {
    levelIndex_ = index;
    level_      = &allLevels()[index];
    mirrors_    = level_->mirrors;                // working copy: only the yaw changes in play
    door_       = level_->door;
    door_.openAmount = 0.0f;
    door_.opening    = false;
    solved_       = false;
    paused_       = false;
    roomProgress_ = 0.0f;
    stateTime_    = 0.0f;
    levelClock_   = 0.0f;                         // the start-up flicker begins now
    state_        = GameState::Playing;
    spawnRequested_ = true;
    retrace();
}

void Game::startGame()  { loadLevel(0); }
void Game::restartAll() { loadLevel(0); }
void Game::resetLevel() { if (interactive() || paused_) loadLevel(levelIndex_); }

bool Game::interactive() const {
    return state_ == GameState::Playing || state_ == GameState::Solved ||
           state_ == GameState::DoorOpening || state_ == GameState::DoorOpen;
}

void Game::togglePause() {
    if (interactive()) paused_ = !paused_;
}

bool Game::turnMirror(int index, float deltaDeg) {
    if (!interactive() || paused_) return false;
    if (index < 0 || index >= (int)mirrors_.size()) return false;
    mirrors_[index].yawDeg = wrapYawDeg(mirrors_[index].yawDeg + deltaDeg);
    return true;
}

float Game::roomLight() const { return smoothstep01(roomProgress_); }

float Game::flashlightPower() const {
    if (state_ == GameState::Title) return 1.0f;
    return flickerPower(levelClock_);
}

bool Game::takeSpawnRequest() {
    bool r = spawnRequested_;
    spawnRequested_ = false;
    return r;
}

// The laser is traced from the CURRENT mirror angles, so it always matches the picture.
void Game::retrace() {
    sensors_ = level_->sensors;                   // traceLaser resets and sets each sensor's hit flag
    hits_.clear();
    segments_  = traceLaser(level_->emitter, mirrors_, laserBlockers(*level_, door_.openAmount < 0.5f),
                            level_->room, sensors_, 8, &hits_);
    sensorLive_ = !sensors_.empty();              // solved = the beam reaches EVERY sensor at the same time
    for (const Sensor& s : sensors_) sensorLive_ = sensorLive_ && s.hit;
}

void Game::finishLevel(GameEvents& ev) {
    if (levelIndex_ + 1 < (int)allLevels().size()) {
        loadLevel(levelIndex_ + 1);               // next level: only data changes
        ev.levelLoaded = true;
    } else {
        state_ = GameState::LevelComplete;        // that was the last one: ending screen
        ev.levelComplete = true;
    }
}

GameEvents Game::update(float dt, Vec2 playerXZ) {
    GameEvents ev;
    if (paused_) return ev;                       // pausing freezes the whole world, including animations
    worldTime_ += dt;
    if (!interactive()) return ev;                // title and ending screens: the scene just stands there

    stateTime_  += dt;
    levelClock_ += dt;
    retrace();

    switch (state_) {
    case GameState::Playing:
        if (sensorLive_) {                        // the beam reached the sensor: latch it
            solved_ = true;
            state_  = GameState::Solved;
            stateTime_ = 0.0f;
            ev.solved = true;
        }
        break;

    case GameState::Solved:                       // a short beat: the sensor glows, the beacon turns green
        if (stateTime_ >= SOLVED_DELAY) {
            state_ = GameState::DoorOpening;
            door_.opening = true;
            stateTime_ = 0.0f;
            ev.doorOpening = true;
        }
        break;

    case GameState::DoorOpening: {                // door slides up, room light fades in (same 2 s)
        float t = clampf(stateTime_ / DOOR_TIME, 0.0f, 1.0f);
        door_.openAmount = smoothstep01(t);
        roomProgress_    = t;
        if (t >= 1.0f) state_ = GameState::DoorOpen;
        break;
    }
    default:
        break;
    }

    // Walking into the exit zone (behind the open door) finishes the level.
    if (state_ == GameState::DoorOpening || state_ == GameState::DoorOpen) {
        const Box& z = level_->exitZone;
        bool inside = playerXZ.x >= z.min.x && playerXZ.x <= z.max.x &&
                      playerXZ.y >= z.min.z && playerXZ.y <= z.max.z;   // Vec2.y holds world Z
        if (inside) finishLevel(ev);
    }
    return ev;
}
