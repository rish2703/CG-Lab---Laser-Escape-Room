// game.cpp - the game state machine. See game.h.
#include "game/game.h"
#include "core/collision.h"
#include <cmath>

Game::Game() {
    loadLevel(0);
    state_ = GameState::Title;                    // show the title screen first
}

void Game::loadLevel(int index) {
    loadLevelData(&allLevels()[index], index);
}

void Game::loadLevelData(const Level* level, int index) {
    levelIndex_ = index;
    level_      = level;
    mirrors_    = level_->mirrors;                // working copy: yaw and rail position change in play
    emitter_    = level_->emitter;                // working copy: a turret changes its direction
    caseIndex_  = 0;
    if (level_->turret) {                         // start aimed like the first case
        aimYawDeg_ = targetAimYawDeg_ = level_->cases.empty()
            ? degrees(std::atan2(emitter_.dir.z, emitter_.dir.x)) : level_->cases[0].emitterAimYawDeg;
        emitter_.dir = beamDirFromYawDeg(aimYawDeg_);
    }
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
void Game::resetLevel() {
    if (!(interactive() || paused_)) return;
    int c = caseIndex_;                           // R restores the CURRENT case, not the first one
    loadLevelData(level_, levelIndex_);
    if (c > 0) selectCase(c, true);
}

void Game::startTestLevel(const Level& level) { loadLevelData(&level, -1); }

void Game::selectCase(int caseIndex, bool snapTurret) {
    if (level_->cases.empty()) return;
    int c = caseIndex < 0 ? 0 : (caseIndex >= (int)level_->cases.size() ? (int)level_->cases.size() - 1 : caseIndex);
    caseIndex_ = c;
    mirrors_   = caseMirrors(*level_, c, false);  // the mirrors go back to the case's start poses
    targetAimYawDeg_ = level_->cases[c].emitterAimYawDeg;
    if (snapTurret) {
        aimYawDeg_ = targetAimYawDeg_;
        emitter_.dir = beamDirFromYawDeg(aimYawDeg_);
    }
    retrace();
}

// Would a mirror stand (a 0.8 x 0.8 m footprint) at newPos overlap anything solid?
bool Game::canPlaceMirror(int index, Vec3 newPos) const {
    const Vec2 smin = { newPos.x - 0.4f, newPos.z - 0.4f }, smax = { newPos.x + 0.4f, newPos.z + 0.4f };
    auto hits = [&](const Box& b) { return boxesOverlap2D(smin, smax, toXZ(b.min), toXZ(b.max)); };

    for (const Box& b : level_->obstacles) if (hits(b)) return false;
    if (door_.openAmount <= 0.9f && hits(door_.closedBox)) return false;
    for (const Prop& p : level_->props)     if (hits(p.box)) return false;
    for (int i = 0; i < (int)mirrors_.size(); ++i) {              // other mirrors and the splitter
        if (i == index) continue;
        const Vec3& q = mirrors_[i].pos;
        if (boxesOverlap2D(smin, smax, { q.x - 0.4f, q.z - 0.4f }, { q.x + 0.4f, q.z + 0.4f })) return false;
    }
    // Never slide a stand onto the player (the player circle has radius 0.3, plus a little margin).
    if (circleOverlapsBox(playerXZ_, 0.35f, smin, smax)) return false;
    return true;
}

bool Game::slideMirror(int index, int deltaSteps) {
    if (!interactive() || paused_) return false;
    if (index < 0 || index >= (int)mirrors_.size() || !mirrors_[index].hasRail()) return false;
    Mirror trial = mirrors_[index];
    setSlideStep(trial, trial.slideStep + deltaSteps);            // clamped to the rail
    if (trial.slideStep == mirrors_[index].slideStep) return false;   // already at the end of the rail
    if (!canPlaceMirror(index, trial.pos)) return false;
    mirrors_[index] = trial;
    return true;
}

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
    if (mirrors_[index].kind == MirrorKind::Splitter) return false;   // the splitter is fixed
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
    segments_  = traceLaser(emitter_, mirrors_, laserBlockers(*level_, door_.openAmount < 0.5f),
                            level_->room, sensors_, 8, &hits_);
    sensorLive_ = !sensors_.empty();              // solved = the beam reaches EVERY sensor at the same time
    for (const Sensor& s : sensors_) sensorLive_ = sensorLive_ && s.hit;
}

void Game::finishLevel(GameEvents& ev) {
    if (levelIndex_ >= 0 && levelIndex_ + 1 < (int)allLevels().size()) {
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

    playerXZ_ = playerXZ;

    // The turret eases towards its target aim at TURRET_SPEED degrees per second (shortest way round).
    if (level_->turret) {
        float diff = wrapYawDeg(targetAimYawDeg_ - aimYawDeg_);
        float step = TURRET_SPEED * dt;
        aimYawDeg_ = std::fabs(diff) <= step ? targetAimYawDeg_ : aimYawDeg_ + (diff > 0 ? step : -step);
        emitter_.dir = beamDirFromYawDeg(aimYawDeg_);
    }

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
