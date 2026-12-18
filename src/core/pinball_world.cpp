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

} // namespace

PinballWorld::~PinballWorld() { shutdown(); }

bool PinballWorld::init(const data::TableDef& table, const cfg::TuningConfig& tuning) {
    shutdown();
    table_ = &table;
    tuning_ = tuning;
    world_ = std::make_unique<b2World>(b2Vec2(0.0f, tuning_.gravityMps2));
    world_->SetAllowSleeping(true);
    world_->SetContactListener(&contactListener_);
    buildTableGeometry();
    reset();
    return true;
}

void PinballWorld::shutdown() {
    clearBalls();
    flippers_[0] = {};
    flippers_[1] = {};
    for (int i = 0; i < data::kMaxDropTargets; ++i) dropTargetFixtures_[i] = nullptr;
    for (int i = 0; i < data::kMaxHoles; ++i) alcoveGateFixtures_[i] = nullptr;
    centerPostFixture_ = nullptr;
    kickbackFixture_ = nullptr;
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
    centerPostTimer_ = 0.0f;
    kickbackArmed_ = true;
    kickbackCooldown_ = 0.0f;
    kickbackFlashTimer_ = 0.0f;
    lockedBalls_ = 0;
    lightShow_.setBaseMode(LightMode::Idle);
    lightShow_.update(0.0f, 0);

    for (int i = 0; i < data::kMaxBumpers; ++i) {
        bumperSnaps_[i].flashTimer = bumperSnaps_[i].recoil01 = bumperCooldowns_[i] = 0.0f;
    }
    for (int i = 0; i < data::kMaxSlingshots; ++i) {
        slingshotSnaps_[i].flashTimer = slingCooldowns_[i] = 0.0f;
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
        const data::FlipperDef fDefs[2] = {table_->leftFlipper, table_->rightFlipper};
        for (int i = 0; i < 2; ++i) {
            if (!flippers_[i].body) continue;
            flippers_[i].body->SetTransform(
                b2Vec2(cfg::pxToM(fDefs[i].pivotPx.x), cfg::pxToM(fDefs[i].pivotPx.y)),
                fDefs[i].restAngleRad);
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
    for (int i = 0; i < 2; ++i) {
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
        kickbackArmed_ = true;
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
    return spawnBall(std::max(16.0f, std::min(222.0f, xPx)),
                     std::max(24.0f, std::min(310.0f, yPx)), type, vxMps, vyMps, canBallSave);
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
    bs.body->SetAwake(true);
    bs.body->ApplyLinearImpulseToCenter(b2Vec2(ixNs, iyNs), true);
    clampBallVelocity(ballIdx, tuning_.ballMaxSpeedMps);
}

void PinballWorld::setKickbackArmed(bool armed) {
    kickbackArmed_ = armed;
}

void PinballWorld::triggerCenterPost(float durationSec, EventBus& bus) {
    raiseCenterPost(durationSec, bus);
}

void PinballWorld::setFlipperSpeedScale(float scale) {
    flipperSpeedScale_ = std::max(0.45f, std::min(1.25f, scale));
}

void PinballWorld::setComboDecayScale(float scale) {
    comboDecayScale_ = std::max(0.5f, std::min(2.5f, scale));
}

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

void PinballWorld::addCombo(int delta, float decaySec) {
    if (delta <= 0) return;
    comboCount_ += delta;
    comboDecayTimer_ = std::max(comboDecayTimer_, decaySec);
}

void PinballWorld::destroyBallSlot(int idx) {
    if (balls_[idx].body && world_) world_->DestroyBody(balls_[idx].body);
    balls_[idx] = {};
    ballSnaps_[idx] = {};
}

int PinballWorld::activeBallCount() const {
    int count = 0;
    for (int i = 0; i < cfg::kMaxBalls; ++i) if (balls_[i].active) ++count;
    return count;
}

bool PinballWorld::hasBallInShooter() const {
    for (int i = 0; i < cfg::kMaxBalls; ++i) if (balls_[i].active && !balls_[i].inPlayfield) return true;
    return false;
}

int PinballWorld::inPlayfieldBallCount() const {
    int count = 0;
    for (int i = 0; i < cfg::kMaxBalls; ++i) if (balls_[i].active && balls_[i].inPlayfield) ++count;
    return count;
}

bool PinballWorld::isBallSaveRescuing() const {
    for (int i = 0; i < cfg::kMaxBalls; ++i) if (balls_[i].active && balls_[i].rescuing) return true;
    return false;
}

bool PinballWorld::rolloverLit(int i) const {
    return (i >= 0 && i < data::kMaxRollovers) ? rolloverLit_[i] : false;
}

int PinballWorld::rolloverLitCount() const {
    int count = 0;
    const int limit = table_ ? std::min(table_->rolloverCount, data::kMaxRollovers) : 0;
    for (int i = 0; i < limit; ++i) if (rolloverLit_[i]) ++count;
    return count;
}

bool PinballWorld::dropTargetDown(int i) const {
    return (i >= 0 && i < data::kMaxDropTargets) ? dropTargetDown_[i] : false;
}

int PinballWorld::dropTargetsDownCount() const {
    int count = 0;
    const int limit = table_ ? std::min(table_->dropTargetCount, data::kMaxDropTargets) : 0;
    for (int i = 0; i < limit; ++i) if (dropTargetDown_[i]) ++count;
    return count;
}

bool PinballWorld::alcoveUnlocked(int i) const {
    return (i >= 0 && i < data::kMaxHoles) ? alcoveUnlocked_[i] : false;
}

void PinballWorld::updateAlcoveGate(int idx) {
    if (idx < 0 || idx >= data::kMaxHoles || !alcoveGateFixtures_[idx]) return;
    b2Filter filter = alcoveGateFixtures_[idx]->GetFilterData();
    filter.maskBits = alcoveUnlocked_[idx] ? 0x0000 : 0xFFFF;
    alcoveGateFixtures_[idx]->SetFilterData(filter);
}

void PinballWorld::setDropTargetActive(int idx, bool active) {
    if (idx < 0 || idx >= data::kMaxDropTargets || !dropTargetFixtures_[idx]) return;
    b2Filter filter = dropTargetFixtures_[idx]->GetFilterData();
    filter.maskBits = active ? 0xFFFF : 0x0000;
    dropTargetFixtures_[idx]->SetFilterData(filter);
}

void PinballWorld::setCenterPostRaised(bool raised) {
    if (!centerPostFixture_) return;
    b2Filter filter = centerPostFixture_->GetFilterData();
    filter.maskBits = raised ? 0xFFFF : 0x0000;
    centerPostFixture_->SetFilterData(filter);
}

void PinballWorld::raiseCenterPost(float durationSec, EventBus& bus) {
    if (!table_) return;
    centerPostTimer_ = std::max(centerPostTimer_, durationSec);
    setCenterPostRaised(true);
    lightShow_.triggerFlash(LedColor::Cyan, 0.25f);
    bus.push({EventType::UiClick, table_->centerPostPosPx.x, table_->centerPostPosPx.y, 0.9f, 0, 5});
}

void PinballWorld::unlockAlcove(int idx, EventBus& bus) {
    if (!table_ || idx < 0 || idx >= table_->holeCount || alcoveUnlocked_[idx]) return;
    alcoveUnlocked_[idx] = true;
    updateAlcoveGate(idx);
    const auto& h = table_->holes[idx];
    lightShow_.triggerFlash((idx == 0) ? LedColor::Amber : LedColor::Cyan, 0.35f);
    bus.push({EventType::BarrierShattered, h.posPx.x, h.posPx.y, 1.0f, idx, static_cast<uint8_t>(idx)});
}

void PinballWorld::step(float dtSec, const PinballInput& input, EventBus& bus, Rng& rng) {
    if (!world_ || !table_) return;

    for (int i = 0; i < table_->bumperCount; ++i) {
        bumperSnaps_[i].flashTimer = std::max(0.0f, bumperSnaps_[i].flashTimer - dtSec);
        bumperSnaps_[i].recoil01 = std::max(0.0f, bumperSnaps_[i].recoil01 - dtSec * 6.5f);
        bumperCooldowns_[i] = std::max(0.0f, bumperCooldowns_[i] - dtSec);
    }
    for (int i = 0; i < table_->slingshotCount; ++i) {
        slingshotSnaps_[i].flashTimer = std::max(0.0f, slingshotSnaps_[i].flashTimer - dtSec);
        slingCooldowns_[i] = std::max(0.0f, slingCooldowns_[i] - dtSec);
    }
    for (int i = 0; i < table_->rolloverCount; ++i) {
        rolloverCooldowns_[i] = std::max(0.0f, rolloverCooldowns_[i] - dtSec);
    }
    if (dropResetTimer_ > 0.0f) {
        dropResetTimer_ = std::max(0.0f, dropResetTimer_ - dtSec);
        if (dropResetTimer_ == 0.0f) {
            bool blocked = false;
            for (int b = 0; b < cfg::kMaxBalls && !blocked; ++b) {
                if (!balls_[b].active || !balls_[b].body || balls_[b].onRail || balls_[b].rescuing) continue;
                const b2Vec2 bp = balls_[b].body->GetPosition();
                for (int t = 0; t < table_->dropTargetCount; ++t) {
                    if (std::hypot(cfg::mToPx(bp.x) - table_->dropTargets[t].centerPx.x,
                                   cfg::mToPx(bp.y) - table_->dropTargets[t].centerPx.y) < 14.0f) {
                        blocked = true;
                        break;
                    }
                }
            }
            if (blocked) dropResetTimer_ = 0.2f;
            else for (int t = 0; t < table_->dropTargetCount; ++t) {
                dropTargetDown_[t] = false;
                setDropTargetActive(t, true);
            }
        }
    }

    spinnerCooldown_ = std::max(0.0f, spinnerCooldown_ - dtSec);
    kickbackCooldown_ = std::max(0.0f, kickbackCooldown_ - dtSec);
    kickbackFlashTimer_ = std::max(0.0f, kickbackFlashTimer_ - dtSec);
    if (centerPostTimer_ > 0.0f) {
        centerPostTimer_ = std::max(0.0f, centerPostTimer_ - dtSec);
        if (centerPostTimer_ == 0.0f) setCenterPostRaised(false);
    }
    if (comboDecayTimer_ > 0.0f) {
        comboDecayTimer_ = std::max(0.0f, comboDecayTimer_ - (dtSec / comboDecayScale_));
        if (comboDecayTimer_ == 0.0f) comboCount_ = 0;
    }
    if (ballSaveTimer_ > 0.0f && inPlayfieldBallCount() > 0) {
        ballSaveTimer_ = std::max(0.0f, ballSaveTimer_ - dtSec);
    }

    updateFlippers(input, bus);
    updatePlunger(input);
    updateNudge(dtSec, input, bus);

    const float subDt = dtSec / static_cast<float>(cfg::kPhysicsSubSteps);
    const float maxSpeedSq = tuning_.ballMaxSpeedMps * tuning_.ballMaxSpeedMps;
    for (int sub = 0; sub < cfg::kPhysicsSubSteps; ++sub) {
        world_->Step(subDt, cfg::kBox2DVelIters, cfg::kBox2DPosIters);
        processPendingHits(bus, rng);
        for (int i = 0; i < cfg::kMaxBalls; ++i) {
            if (!balls_[i].active || !balls_[i].body || balls_[i].captured ||
                balls_[i].onRail || balls_[i].rescuing) continue;
            b2Vec2 vel = balls_[i].body->GetLinearVelocity();
            const float spdSq = vel.LengthSquared();
            if (spdSq > maxSpeedSq && spdSq > 0.0001f) {
                vel *= (tuning_.ballMaxSpeedMps / std::sqrt(spdSq));
                balls_[i].body->SetLinearVelocity(vel);
            }
        }
    }

    if (spinnerVelRadPerSec_ > 0.25f) {
        const float dAng = spinnerVelRadPerSec_ * dtSec;
        spinnerAngleRad_ += dAng;
        spinnerTickAccum_ += dAng;
        while (spinnerTickAccum_ >= 3.14159265f) {
            spinnerTickAccum_ -= 3.14159265f;
            bus.push({EventType::SpinnerTick, table_->spinner.centerPx.x, table_->spinner.centerPx.y, 0.8f, 1, 0});
        }
        spinnerVelRadPerSec_ = std::max(0.0f, spinnerVelRadPerSec_ - 18.0f * dtSec);
    } else {
        spinnerVelRadPerSec_ = 0.0f;
    }

    updateHolesAndDrains(dtSec, bus, rng);

    const int activeBalls = activeBallCount();
    if (tilted_) lightShow_.setBaseMode(LightMode::Tilt);
    else if (activeBalls > 1) lightShow_.setBaseMode(LightMode::Multiball);
    else if (comboCount_ >= 2) lightShow_.setBaseMode(LightMode::Combo);
    else lightShow_.setBaseMode(LightMode::Idle);
    lightShow_.update(dtSec, comboCount_);
    for (int i = 0; i < table_->ledCount; ++i) ledStates_[i] = lightShow_.sample(i, table_->ledCount);

    syncSnapshotsAndWireframes();
}

void PinballWorld::pushTrailSample(BallSnapshot& snap, float xPx, float yPx) {
    snap.trail[snap.trailHead] = {xPx, yPx};
    snap.trailHead = (snap.trailHead + 1) % BallSnapshot::kTrailLen;
    if (snap.trailCount < BallSnapshot::kTrailLen) ++snap.trailCount;
}

void PinballWorld::syncSnapshotsAndWireframes() {
    circleFixtures_.resize(staticCircleCount_);
    polygonFixtures_.resize(staticPolyCount_);

    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        const BallSlot& bs = balls_[i];
        BallSnapshot& snap = ballSnaps_[i];
        snap.active = bs.active;
        snap.type = bs.type;
        snap.radiusPx = bs.radiusPx;
        snap.captured = bs.captured;
        snap.inPlayfield = bs.inPlayfield;
        snap.onRail = bs.onRail;
        snap.railProgress = bs.railProgress;
        snap.rescuing = bs.rescuing;
        snap.rescueProgress01 = bs.rescuing
            ? std::max(0.0f, std::min(1.0f, 1.0f - (bs.rescueTimer / kRescueDurationSec)))
            : 0.0f;
        if (!bs.active || !bs.body) continue;

        const b2Vec2 pos = bs.body->GetPosition();
        const b2Vec2 vel = bs.body->GetLinearVelocity();
        snap.xPx = cfg::mToPx(pos.x);
        snap.yPx = cfg::mToPx(pos.y);
        snap.vxPx = cfg::mToPx(vel.x);
        snap.vyPx = cfg::mToPx(vel.y);
        pushTrailSample(snap, snap.xPx, snap.yPx);
        circleFixtures_.push_back({snap.xPx, snap.yPx, snap.radiusPx, static_cast<uint8_t>(WireKind::Ball)});
    }

    for (int i = 0; i < 2; ++i) {
        const FlipperSlot& fl = flippers_[i];
        if (!fl.body || !fl.fixture) continue;
        const b2Transform xf = fl.body->GetTransform();
        flipperSnaps_[i].pivotXPx = cfg::mToPx(xf.p.x);
        flipperSnaps_[i].pivotYPx = cfg::mToPx(xf.p.y);
        flipperSnaps_[i].angleRad = fl.body->GetAngle();

        const b2PolygonShape* poly = static_cast<const b2PolygonShape*>(fl.fixture->GetShape());
        WirePoly wp{};
        wp.count = std::min<int>(poly->m_count, 8);
        wp.kind = static_cast<uint8_t>(WireKind::Flipper);
        for (int v = 0; v < wp.count; ++v) {
            const b2Vec2 worldV = b2Mul(xf, poly->m_vertices[v]);
            wp.verts[v] = {cfg::mToPx(worldV.x), cfg::mToPx(worldV.y)};
        }
        polygonFixtures_.push_back(wp);
    }
}

} // namespace core
