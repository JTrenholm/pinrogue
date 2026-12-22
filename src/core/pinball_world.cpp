#include "core/pinball_world.h"

#include <algorithm>
#include <cmath>

namespace core {

namespace {

float ballDensityForType(BallType type) {
    switch (type) {
        case BallType::Volt: return 1.8f;
        case BallType::Iron: return 2.6f;
        case BallType::Mini: return 1.2f;
        default: return 2.0f;
    }
}

float ballRadiusForType(BallType type) {
    return (type == BallType::Mini) ? 5.0f : 7.0f;
}

}

PinballWorld::~PinballWorld() { shutdown(); }

bool PinballWorld::init(const data::TableDef& table, const cfg::TuningConfig& tuning) {
    shutdown();
    ownedTable_ = table;
    table_ = &ownedTable_;
    tuning_ = tuning;
    world_ = std::make_unique<b2World>(b2Vec2(0.0f, tuning_.gravityMps2));
    world_->SetAllowSleeping(true);
    world_->SetContactListener(&contactListener_);
    buildTableGeometry();
    reset();
    return true;
}

data::FlipperDef PinballWorld::flipperDefAt(int i) const {
    if (!table_) return {};
    if (i == 0) return table_->leftFlipper;
    if (i == 1) return table_->rightFlipper;
    const int uIdx = i - 2;
    if (uIdx >= 0 && uIdx < table_->upperFlipperCount && uIdx < 2) {
        return table_->upperFlippers[uIdx];
    }
    return {};
}

void PinballWorld::shutdown() {
    clearBalls();
    for (int i = 0; i < data::kMaxFlippers; ++i) flippers_[i] = {};
    flipperCount_ = 2;
    for (int i = 0; i < data::kMaxBumpers; ++i) bumperFixtures_[i] = nullptr;
    for (int i = 0; i < data::kMaxGears; ++i) gearFixtures_[i] = nullptr;
    for (int i = 0; i < data::kMaxMovingObstacles; ++i) {
        movingObstacleBodies_[i] = nullptr;
        movingObstacleFixtures_[i] = nullptr;
    }
    for (int i = 0; i < kMaxRetractWallFixtures; ++i) retractWallFixtures_[i] = nullptr;
    retractWallFixtureCount_ = 0;
    bossArenaActive_ = false;
    arenaRetract01_ = 0.0f;
    arenaFixturesRetracted_ = false;
    for (int i = 0; i < data::kMaxDropTargets; ++i) dropTargetFixtures_[i] = nullptr;
    for (int i = 0; i < data::kMaxHoles; ++i) alcoveGateFixtures_[i] = nullptr;
    centerPostFixture_ = nullptr;
    kickbackFixture_ = nullptr;
    maxKickbackCharges_ = 1;
    kickbackCharges_ = 1;
    groundBody_ = nullptr;
    world_.reset();
    table_ = nullptr;
    wallSegments_.clear();
    circleFixtures_.clear();
    polygonFixtures_.clear();
}

void PinballWorld::reset() {
    clearBalls();
    pendingHitCount_ = 0;
    plungerCharge01_ = 0.0f;
    prevPlungerHeld_ = false;
    spinnerAngleRad_ = spinnerVelRadPerSec_ = spinnerTickAccum_ = spinnerCooldown_ = 0.0f;
    ballSaveTimer_ = 0.0f;
    ballSaveArmed_ = false;
    nudgeHeat_ = nudgeCooldown_ = 0.0f;
    tilted_ = false;
    comboCount_ = 0;
    comboDecayTimer_ = dropResetTimer_ = 0.0f;
    flipperSpeedScale_ = 1.0f;
    comboDecayScale_ = 1.0f;
    ballDensityScale_ = 1.0f;
    rampClearedCount_ = 0;
    rampKickbackCounter_ = 0;
    centerPostTimer_ = 0.0f;
    kickbackCharges_ = maxKickbackCharges_;
    kickbackCooldown_ = 0.0f;
    kickbackFlashTimer_ = 0.0f;
    lockedBalls_ = 0;
    multiballExtraCount_ = 2;
    warpFlashTimer_[0] = warpFlashTimer_[1] = 0.0f;
    bossArenaActive_ = false;
    arenaRetract01_ = 0.0f;
    syncArenaFixtures(false);
    lightShow_.setBaseMode(LightMode::Idle);
    lightShow_.update(0.0f, 0);

    for (int i = 0; i < data::kMaxBumpers; ++i) {
        bumperSnaps_[i].flashTimer = bumperSnaps_[i].recoil01 = bumperCooldowns_[i] = 0.0f;
    }
    for (int i = 0; i < data::kMaxSlingshots; ++i) {
        slingshotSnaps_[i].flashTimer = slingCooldowns_[i] = 0.0f;
    }
    for (int i = 0; i < data::kMaxGears; ++i) {
        gearSnaps_[i].angleRad = gearSnaps_[i].flashTimer = gearCooldowns_[i] = 0.0f;
    }
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        flipperHitCooldown_[i] = 0.0f;
    }
    simTimeSec_ = 0.0f;
    for (int i = 0; i < data::kMaxMovingObstacles; ++i) {
        movingObstacleSnaps_[i].flashTimer = movingObstacleSnaps_[i].recoil01 = movingObstacleCooldowns_[i] = 0.0f;
        if (world_ && table_ && i < table_->movingObstacleCount && movingObstacleBodies_[i]) {
            const auto& mo = table_->movingObstacles[i];
            const float u = 0.5f - 0.5f * std::cos(mo.phaseOffset);
            const float px = mo.startPx.x + (mo.endPx.x - mo.startPx.x) * u;
            const float py = mo.startPx.y + (mo.endPx.y - mo.startPx.y) * u;
            movingObstacleBodies_[i]->SetTransform(b2Vec2(cfg::pxToM(px), cfg::pxToM(py)), 0.0f);
            movingObstacleBodies_[i]->SetLinearVelocity(b2Vec2_zero);
            movingObstacleSnaps_[i].xPx = px;
            movingObstacleSnaps_[i].yPx = py;
        }
    }
    for (int i = 0; i < data::kMaxRollovers; ++i) {
        rolloverLit_[i] = false;
        rolloverCooldowns_[i] = 0.0f;
    }
    for (int i = 0; i < data::kMaxDropTargets; ++i) {
        dropTargetDown_[i] = false;
        setDropTargetActive(i, true);
    }
    for (int i = 0; i < data::kMaxHoles; ++i) {
        alcoveUnlocked_[i] = (table_ && i < table_->holeCount) ? !table_->holes[i].startsLocked : false;
        updateAlcoveGate(i);
    }
    setCenterPostRaised(false);
    if (world_ && table_) {
        for (int i = 0; i < flipperCount_; ++i) {
            if (!flippers_[i].body) continue;
            const data::FlipperDef fd = flipperDefAt(i);
            flippers_[i].body->SetTransform(
                b2Vec2(cfg::pxToM(fd.pivotPx.x), cfg::pxToM(fd.pivotPx.y)),
                fd.restAngleRad);
            flippers_[i].body->SetAngularVelocity(0.0f);
            flippers_[i].prevPressed = false;
        }
    }
    syncSnapshotsAndWireframes();
}

void PinballWorld::applyTuning(const cfg::TuningConfig& tuning) {
    tuning_ = tuning;
    if (!world_) return;
    world_->SetGravity(b2Vec2(0.0f, tuning_.gravityMps2));
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (!balls_[i].active || !balls_[i].body || !balls_[i].fixture) continue;
        balls_[i].body->SetLinearDamping(tuning_.ballLinearDamping);
        balls_[i].fixture->SetRestitution(tuning_.ballRestitution);
        balls_[i].fixture->SetFriction(tuning_.ballFriction);
        if (!balls_[i].captured && !balls_[i].onRail && !balls_[i].rescuing) {
            balls_[i].body->SetAwake(true);
        }
    }
    for (int i = 0; i < flipperCount_; ++i) {
        if (flippers_[i].fixture) flippers_[i].fixture->SetRestitution(tuning_.flipperRestitution);
        if (flippers_[i].joint) flippers_[i].joint->SetMaxMotorTorque(tuning_.flipperMaxTorqueNm * kFlipperTorqueScale);
    }
}

int PinballWorld::spawnBall(float xPx, float yPx, BallType type, float vxMps, float vyMps, bool canBallSave) {
    if (!world_ || !table_) return -1;
    const bool shooterTarget = (xPx >= table_->shooterExitXPx);
    if (shooterTarget && hasBallInShooter()) return -1;

    int slot = -1;
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (!balls_[i].active) { slot = i; break; }
    }
    if (slot < 0) return -1;

    const bool wasEmpty = (activeBallCount() == 0);
    if (wasEmpty) {
        tilted_ = false;
        nudgeHeat_ = 0.0f;
    }

    const float radiusPx = ballRadiusForType(type);
    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position.Set(cfg::pxToM(xPx), cfg::pxToM(yPx));
    bd.linearVelocity.Set(vxMps, vyMps);
    bd.linearDamping = tuning_.ballLinearDamping;
    bd.angularDamping = 0.05f;
    bd.bullet = true;
    b2Body* body = world_->CreateBody(&bd);
    if (!body) return -1;

    b2CircleShape circle;
    circle.m_radius = cfg::pxToM(radiusPx);
    b2FixtureDef fd;
    fd.shape = &circle;
    fd.density = ballDensityForType(type) * ballDensityScale_;
    fd.restitution = tuning_.ballRestitution;
    fd.friction = tuning_.ballFriction;
    fd.userData.pointer = packFixtureData(FixtureKind::Ball, slot);

    BallSlot& bs = balls_[slot];
    bs = {};
    bs.body = body;
    bs.fixture = body->CreateFixture(&fd);
    bs.active = true;
    bs.type = type;
    bs.radiusPx = radiusPx;
    bs.inPlayfield = !shooterTarget;
    bs.canBallSave = (type == BallType::Mini) ? false : canBallSave;
    if (wasEmpty && !bs.inPlayfield) {
        kickbackCharges_ = maxKickbackCharges_;
    }

    BallSnapshot& snap = ballSnaps_[slot];
    snap = {};
    snap.active = true;
    snap.type = type;
    snap.xPx = xPx;
    snap.yPx = yPx;
    snap.vxPx = cfg::mToPx(vxMps);
    snap.vyPx = cfg::mToPx(vyMps);
    snap.radiusPx = radiusPx;
    snap.inPlayfield = bs.inPlayfield;
    pushTrailSample(snap, xPx, yPx);

    if (!bs.inPlayfield) {
        ballSaveArmed_ = bs.canBallSave;
        ballSaveTimer_ = 0.0f;
    } else if (bs.canBallSave && ballSaveTimer_ <= 0.0f && tuning_.ballSaveSec > 0.0f) {
        ballSaveTimer_ = tuning_.ballSaveSec;
        ballSaveArmed_ = false;
    }
    return slot;
}

int PinballWorld::spawnPlayfieldBall(float xPx, float yPx, float vxMps, float vyMps,
                                     BallType type, bool canBallSave) {
    const float maxY = table_ ? (table_->funnelTopYPx - 16.0f) : 310.0f;
    return spawnBall(std::max(16.0f, std::min(222.0f, xPx)),
                     std::max(24.0f, std::min(maxY, yPx)), type, vxMps, vyMps, canBallSave);
}

int PinballWorld::spawnBallInShooter(BallType type) {
    if (!table_ || hasBallInShooter()) return -1;
    return spawnBall(table_->plungerSpawnPx.x, table_->plungerSpawnPx.y, type, 0.0f, 0.0f, true);
}

void PinballWorld::clearBalls() {
    for (int i = 0; i < cfg::kMaxBalls; ++i) destroyBallSlot(i);
    lockedBalls_ = 0;
}

void PinballWorld::sacrificeActiveBalls(EventBus& bus) {
    if (!table_) return;
    float vx = table_->centerlineX, vy = 220.0f;
    int count = 0;
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (!balls_[i].active) continue;
        if (balls_[i].inPlayfield && count == 0) {
            vx = ballSnaps_[i].xPx;
            vy = ballSnaps_[i].yPx;
        }
        ++count;
    }
    bus.push({EventType::PortalEntered, vx, vy, 1.2f, count, 1});
    clearBalls();
    tilted_ = false;
    nudgeHeat_ = comboDecayTimer_ = ballSaveTimer_ = 0.0f;
    ballSaveArmed_ = false;
    comboCount_ = 0;
    lightShow_.triggerFlash(LedColor::Violet, 0.50f);
    syncSnapshotsAndWireframes();
}

void PinballWorld::applyBallImpulse(int ballIdx, float ixNs, float iyNs) {
    if (ballIdx < 0 || ballIdx >= cfg::kMaxBalls) return;
    BallSlot& bs = balls_[ballIdx];
    if (!bs.active || !bs.body || bs.captured || bs.onRail || bs.rescuing) return;
    const float mScale = massScaleForBall(bs, 0.65f, 3.2f);
    bs.body->SetAwake(true);
    bs.body->ApplyLinearImpulseToCenter(b2Vec2(ixNs * mScale, iyNs * mScale), true);
    clampBallVelocity(ballIdx, tuning_.ballMaxSpeedMps);
}

void PinballWorld::warpBallTo(int ballIdx, float xPx, float yPx, float vxMps, float vyMps) {
    if (ballIdx < 0 || ballIdx >= cfg::kMaxBalls) return;
    BallSlot& bs = balls_[ballIdx];
    if (!bs.active || !bs.body || bs.captured || bs.onRail || bs.rescuing) return;
    const float maxY = table_ ? (table_->funnelTopYPx - 36.0f) : 290.0f;
    const float cx = std::max(18.0f, std::min(220.0f, xPx));
    const float cy = std::max(28.0f, std::min(maxY, yPx));
    bs.body->SetAwake(true);
    bs.body->SetTransform(b2Vec2(cfg::pxToM(cx), cfg::pxToM(cy)), 0.0f);
    bs.body->SetLinearVelocity(b2Vec2(vxMps, vyMps));
    bs.inPlayfield = true;
    ballSnaps_[ballIdx].xPx = cx;
    ballSnaps_[ballIdx].yPx = cy;
}

void PinballWorld::addBallSaveTime(float sec) {
    if (sec <= 0.0f) return;
    ballSaveTimer_ = std::min(12.0f, ballSaveTimer_ + sec);
}

void PinballWorld::setKickbackArmed(bool armed) {
    kickbackCharges_ = armed ? std::max(kickbackCharges_, 1) : 0;
}
void PinballWorld::setMaxKickbackCharges(int maxCharges) {
    maxKickbackCharges_ = std::max(1, std::min(3, maxCharges));
    kickbackCharges_ = std::min(kickbackCharges_, maxKickbackCharges_);
}
void PinballWorld::addKickbackCharge(int delta) {
    if (delta <= 0) return;
    kickbackCharges_ = std::min(maxKickbackCharges_, kickbackCharges_ + delta);
}
void PinballWorld::refillKickbackCharges() {
    kickbackCharges_ = maxKickbackCharges_;
}
void PinballWorld::triggerCenterPost(float durationSec, EventBus& bus) { raiseCenterPost(durationSec, bus); }
void PinballWorld::setFlipperSpeedScale(float scale) { flipperSpeedScale_ = std::max(0.45f, std::min(1.25f, scale)); }
void PinballWorld::setComboDecayScale(float scale) { comboDecayScale_ = std::max(0.5f, std::min(2.5f, scale)); }

void PinballWorld::setBallDensityScale(float scale) {
    const float clamped = std::max(0.5f, std::min(2.0f, scale));
    if (std::fabs(clamped - ballDensityScale_) < 0.001f) return;
    ballDensityScale_ = clamped;
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (!balls_[i].active || !balls_[i].body || !balls_[i].fixture) continue;
        balls_[i].fixture->SetDensity(ballDensityForType(balls_[i].type) * ballDensityScale_);
        balls_[i].body->ResetMassData();
    }
}

void PinballWorld::setBallVisual(int ballIdx, uint8_t starterBallId, int16_t contentSpriteIdx) {
    if (ballIdx < 0 || ballIdx >= cfg::kMaxBalls) return;
    if (!balls_[ballIdx].active) return;
    balls_[ballIdx].visualStarterBallId = starterBallId;
    balls_[ballIdx].visualContentSpriteIdx = contentSpriteIdx;
    ballSnaps_[ballIdx].visualStarterBallId = starterBallId;
    ballSnaps_[ballIdx].visualContentSpriteIdx = contentSpriteIdx;
}

void PinballWorld::setMultiballExtraCount(int extraCount) {
    multiballExtraCount_ = std::max(2, std::min(4, extraCount));
}

void PinballWorld::addCombo(int delta, float decaySec) {
    if (delta <= 0) return;
    comboCount_ += delta;
    comboDecayTimer_ = std::max(comboDecayTimer_, decaySec);
}

float PinballWorld::massScaleForBall(const BallSlot& bs, float minScale, float maxScale) const {
    if (!bs.body) return 1.0f;
    const float rRefM = cfg::pxToM(7.0f);
    const float refMass = 2.0f * 3.14159265f * rRefM * rRefM;
    const float m = bs.body->GetMass();
    if (m <= 0.0001f || refMass <= 0.0001f) return 1.0f;
    return std::max(minScale, std::min(maxScale, m / refMass));
}

void PinballWorld::destroyBallSlot(int idx) {
    if (balls_[idx].body && world_) world_->DestroyBody(balls_[idx].body);
    balls_[idx] = {};
    ballSnaps_[idx] = {};
}

}
