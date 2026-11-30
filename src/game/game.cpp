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
    wrong_        = false;
    litTime_      = 0.0f;
    roomProgress_ = 0.0f;
    stateTime_    = 0.0f;
    levelClock_   = 0.0f;                         // the start-up flicker begins now
    // A level with cases starts with the terminal waiting and the laser off; a plain level just plays.
    state_        = level_->cases.empty() ? GameState::Playing : GameState::CaseIntro;
    spawnRequested_ = true;
    retrace();
}

void Game::startGame(int levelIndex) {
    int n = (int)allLevels().size();
    loadLevel(levelIndex < 0 ? 0 : (levelIndex >= n ? n - 1 : levelIndex));
}

void Game::restartAll() { loadLevel(0); }

void Game::returnToTitle() {
    loadLevel(0);                                 // Level 1 is the backdrop of the title screen
    state_ = GameState::Title;
}

void Game::startTestLevel(const Level& level) { loadLevelData(&level, -1); }

void Game::resetLevel() {
    if (!(interactive() || paused_)) return;
    if (state_ == GameState::Explain) return;                                   // read the window first
    const bool hasCases = !level_->cases.empty();
    if (hasCases && (state_ == GameState::CaseIntro || state_ == GameState::Question || state_ == GameState::Playing)) {
        // Restore the CURRENT case's start mirrors. An answered question stays answered (the laser stays on).
        mirrors_ = caseMirrors(*level_, caseIndex_, false);
        litTime_ = 0.0f;
        paused_  = false;
        if (state_ == GameState::Question) state_ = GameState::CaseIntro;      // close the question overlay
        retrace();
        return;
    }
    if (hasCases && state_ == GameState::CaseClear) return;                     // the next case starts by itself
    loadLevelData(level_, levelIndex_);           // Level 1, and Level 2 after the final solve: start over
}

void Game::selectCase(int caseIndex, bool snapTurret) {
    if (level_->cases.empty()) return;
    int c = caseIndex < 0 ? 0 : (caseIndex >= (int)level_->cases.size() ? (int)level_->cases.size() - 1 : caseIndex);
    caseIndex_ = c;
    mirrors_   = caseMirrors(*level_, c, false);  // the mirrors go back to the case's start poses
    targetAimYawDeg_ = level_->cases[c].emitterAimYawDeg;
    litTime_ = 0.0f;
    wrong_   = false;
    factTime_ = 0.0f;
    if (interactive()) state_ = GameState::CaseIntro;                           // laser off until the question is answered
    if (snapTurret) {
        aimYawDeg_ = targetAimYawDeg_;
        emitter_.dir = beamDirFromYawDeg(aimYawDeg_);
    }
    retrace();
}

bool Game::interactive() const {
    return state_ == GameState::Playing || state_ == GameState::Solved ||
           state_ == GameState::DoorOpening || state_ == GameState::DoorOpen ||
           state_ == GameState::CaseIntro || state_ == GameState::Question || state_ == GameState::CaseClear ||
           state_ == GameState::Explain;
}

bool Game::canAdjustMirrors() const {
    // Not while the question is open, and not during the short celebration after a case.
    return interactive() && !paused_ && state_ != GameState::Question && state_ != GameState::CaseClear &&
           state_ != GameState::Explain;
}

void Game::togglePause() {
    if (interactive() && state_ != GameState::Question && state_ != GameState::Explain) paused_ = !paused_;
}

bool Game::turnMirror(int index, float deltaDeg) {
    if (!canAdjustMirrors()) return false;
    if (index < 0 || index >= (int)mirrors_.size()) return false;
    if (mirrors_[index].kind == MirrorKind::Splitter) return false;   // the splitter is fixed
    mirrors_[index].yawDeg = wrapYawDeg(mirrors_[index].yawDeg + deltaDeg);
    return true;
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
    if (!canAdjustMirrors()) return false;
    if (index < 0 || index >= (int)mirrors_.size() || !mirrors_[index].hasRail()) return false;
    Mirror trial = mirrors_[index];
    setSlideStep(trial, trial.slideStep + deltaSteps);            // clamped to the rail
    if (trial.slideStep == mirrors_[index].slideStep) return false;   // already at the end of the rail
    if (!canPlaceMirror(index, trial.pos)) return false;
    mirrors_[index] = trial;
    return true;
}

// ---------------------------------------------------------------------------- terminal and question
bool Game::terminalNearby() const {
    if (!level_->hasTerminal || state_ != GameState::CaseIntro) return false;
    return length(playerXZ_ - toXZ(level_->terminalPos)) <= level_->terminalRadius;
}

bool Game::openTerminal() {
    if (paused_ || !terminalNearby()) return false;
    // The question uses the REAL angle at which this case's beam hits the splitter.
    question_ = makeTerminalQuestion(*level_, caseIndex_, caseIndex_);
    wrong_ = false;
    state_ = GameState::Question;
    return true;
}

void Game::closeTerminal() {
    if (state_ == GameState::Question) state_ = GameState::CaseIntro;
}

int Game::answerQuestion(int optionIndex) {
    if (state_ != GameState::Question || optionIndex < 0 || optionIndex > 2) return -1;
    if (optionIndex != question_.correctIndex) {
        wrong_ = true;                            // retry, no penalty
        return 0;
    }
    wrong_    = false;
    fact_     = question_.fact;                   // the real-world line, shown for a few seconds
    factTime_ = 7.0f;
    state_    = GameState::Playing;               // power on: the laser starts, the player aligns the mirrors
    stateTime_ = 0.0f;
    litTime_  = 0.0f;
    retrace();
    return 1;
}

bool Game::dismissExplanation() {
    if (state_ != GameState::Explain) return false;
    stateTime_ = 0.0f;
    if (explainFinal_) {                          // Level 1 / last case: now the door opens
        state_ = GameState::DoorOpening;
        door_.opening = true;
        pendingDoorEvent_ = true;
    } else {                                      // next case: mirrors back to its start poses, laser off, terminal waits
        selectCase(caseIndex_ + 1, false);
        pendingCaseEvent_ = true;
    }
    return true;
}

// ---------------------------------------------------------------------------- queries
float Game::roomLight() const { return smoothstep01(roomProgress_); }

float Game::holdProgress() const { return clampf(litTime_ / HOLD_TIME, 0.0f, 1.0f); }

bool Game::laserOn() const {
    if (level_->cases.empty()) return true;                       // Level 1: always on
    return state_ != GameState::CaseIntro && state_ != GameState::Question;
}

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
    if (!laserOn()) {                             // laser off: no beam, nothing is lit
        segments_.clear();
        sensorLive_ = false;
        return;
    }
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
    if (factTime_ > 0.0f) factTime_ -= dt;
    if (!interactive()) return ev;                // title and ending screens: the scene just stands there
    ev.doorOpening |= pendingDoorEvent_;          // caused by dismissExplanation() since the last frame
    ev.caseStarted |= pendingCaseEvent_;
    pendingDoorEvent_ = pendingCaseEvent_ = false;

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
        if (level_->cases.empty()) {
            if (sensorLive_) {                    // Level 1: the beam reached the sensor, latch it
                explanation_ = makeExplanation(*level_, levelIndex_ + 1, -1, mirrors_, hits_);
                solved_ = true;
                state_  = GameState::Solved;
                stateTime_ = 0.0f;
                ev.solved = true;
            }
        } else {
            // Level 2: BOTH nodes must stay lit for HOLD_TIME without a break (a flicker pass does not count).
            litTime_ = sensorLive_ ? litTime_ + dt : 0.0f;
            if (litTime_ >= HOLD_TIME) {
                explanation_ = makeExplanation(*level_, levelIndex_ + 1, caseIndex_, mirrors_, hits_);
                if (caseIndex_ + 1 >= caseTotal()) {      // the last case: the level is solved
                    solved_ = true;
                    state_  = GameState::Solved;
                    stateTime_ = 0.0f;
                    ev.solved = true;
                } else {                                  // another case follows
                    state_ = GameState::CaseClear;
                    stateTime_ = 0.0f;
                    ev.caseCleared = true;
                }
            }
        }
        break;

    case GameState::CaseClear:                    // a short celebration with the nodes lit, then the next case
        if (stateTime_ >= CASE_CLEAR_TIME) {
            state_ = GameState::Explain;          // the window explains this case; the next one starts when it is closed
            explainFinal_ = false;
        }
        break;

    case GameState::Solved:                       // a short beat: the sensor glows, the beacon turns green
        if (stateTime_ >= SOLVED_DELAY) {
            state_ = GameState::Explain;          // the window explains the solution; the door opens when it is closed
            explainFinal_ = true;
        }
        break;

    case GameState::DoorOpening: {                // door slides up, room light fades in (same 2 s)
        float t = clampf(stateTime_ / DOOR_TIME, 0.0f, 1.0f);
        door_.openAmount = smoothstep01(t);
        roomProgress_    = t;
        if (t >= 1.0f) state_ = GameState::DoorOpen;
        break;
    }
    default:                                      // CaseIntro, Question and Explain wait for the player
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
