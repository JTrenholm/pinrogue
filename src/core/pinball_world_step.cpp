#include "core/pinball_world.h"

#include <algorithm>
#include <cmath>

namespace core {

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

bool PinballWorld::shouldRetractBumper(int i) const {
    if (!table_ || i < 0 || i >= table_->bumperCount) return false;
    if (table_->bossArenaStyle == data::BossArenaStyle::OuterBumpers) {
        if (table_->bumperCount <= 2) return false;
        int minIdx = 0;
        int maxIdx = 0;
        for (int b = 1; b < table_->bumperCount; ++b) {
            if (table_->bumpers[b].posPx.x < table_->bumpers[minIdx].posPx.x) minIdx = b;
            if (table_->bumpers[b].posPx.x >= table_->bumpers[maxIdx].posPx.x) maxIdx = b;
        }
        if (minIdx == maxIdx) maxIdx = (minIdx == 0) ? 1 : 0;
        return (i != minIdx && i != maxIdx);
    }
    return true;
}

bool PinballWorld::shouldRetractGear(int i) const {
    if (!table_ || i < 0 || i >= table_->gearCount) return false;
    return table_->bossArenaStyle != data::BossArenaStyle::GearArena;
}

bool PinballWorld::shouldRetractMovingObstacle(int i) const {
    return table_ && i >= 0 && i < table_->movingObstacleCount;
}

bool PinballWorld::isBumperRetracting(int i) const {
    return (bossArenaActive_ || arenaRetract01_ > 0.01f) && shouldRetractBumper(i);
}

bool PinballWorld::isGearRetracting(int i) const {
    return (bossArenaActive_ || arenaRetract01_ > 0.01f) && shouldRetractGear(i);
}

bool PinballWorld::isMovingObstacleRetracting(int i) const {
    return (bossArenaActive_ || arenaRetract01_ > 0.01f) && shouldRetractMovingObstacle(i);
}

void PinballWorld::syncArenaFixtures(bool retracted) {
    arenaFixturesRetracted_ = retracted;
    if (!table_) return;
    const uint16 mask = retracted ? 0x0000 : 0xFFFF;
    for (int i = 0; i < table_->bumperCount && i < data::kMaxBumpers; ++i) {
        if (!bumperFixtures_[i] || !shouldRetractBumper(i)) continue;
        b2Filter filter = bumperFixtures_[i]->GetFilterData();
        filter.maskBits = mask;
        bumperFixtures_[i]->SetFilterData(filter);
    }
    for (int i = 0; i < table_->gearCount && i < data::kMaxGears; ++i) {
        if (!gearFixtures_[i] || !shouldRetractGear(i)) continue;
        b2Filter filter = gearFixtures_[i]->GetFilterData();
        filter.maskBits = mask;
        gearFixtures_[i]->SetFilterData(filter);
    }
    for (int i = 0; i < table_->movingObstacleCount && i < data::kMaxMovingObstacles; ++i) {
        if (!movingObstacleFixtures_[i] || !shouldRetractMovingObstacle(i)) continue;
        b2Filter filter = movingObstacleFixtures_[i]->GetFilterData();
        filter.maskBits = mask;
        movingObstacleFixtures_[i]->SetFilterData(filter);
        if (retracted && movingObstacleBodies_[i]) {
            movingObstacleBodies_[i]->SetLinearVelocity(b2Vec2_zero);
        }
    }
    for (int i = 0; i < retractWallFixtureCount_ && i < kMaxRetractWallFixtures; ++i) {
        if (!retractWallFixtures_[i]) continue;
        b2Filter filter = retractWallFixtures_[i]->GetFilterData();
        filter.maskBits = mask;
        retractWallFixtures_[i]->SetFilterData(filter);
    }
}

void PinballWorld::setBossArenaActive(bool active, EventBus* bus) {
    if (active && !bossArenaActive_ && bus && table_) {
        bus->push({EventType::NudgeWarn, table_->centerlineX, 160.0f, 1.15f, 0, 13});
    }
    bossArenaActive_ = active;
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

void PinballWorld::updatePlunger(const PinballInput& input) {
    BallSlot* shooterBall = nullptr;
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        BallSlot& bs = balls_[i];
        if (!bs.active || !bs.body || bs.captured || bs.inPlayfield || bs.rescuing || bs.onRail) continue;
        const b2Vec2 pos = bs.body->GetPosition();
        if (cfg::mToPx(pos.x) > 234.0f && cfg::mToPx(pos.y) > table_->plungerZoneMinYPx) {
            shooterBall = &bs;
            break;
        }
    }

    if (input.plungerHeld && shooterBall != nullptr) {
        plungerCharge01_ = std::min(1.0f, plungerCharge01_ + cfg::kFixedDtSec / 0.70f);
    } else if (!input.plungerHeld && prevPlungerHeld_ && plungerCharge01_ > 0.02f && shooterBall != nullptr) {
        const float tunScale = std::max(0.75f, std::min(1.35f,
            0.70f + 0.30f * (tuning_.plungerMaxImpulseNs / 9.5f)));
        const float climbM = cfg::pxToM(std::max(280.0f, table_->plungerSpawnPx.y - 6.0f));
        const float gBase = world_ ? std::max(6.0f, world_->GetGravity().y) : std::max(6.0f, tuning_.gravityMps2);
        const float gEff = gBase * std::max(0.5f, shooterBall->body->GetGravityScale());
        const float vApex = std::sqrt(2.0f * gEff * climbM);
        const float dampComp = 1.0f + tuning_.ballLinearDamping * 1.4f;
        const float launchMin = vApex * 0.92f * dampComp;
        const float launchMax = vApex * 1.38f * dampComp;
        const float rawSpeed = (launchMin + (launchMax - launchMin) * plungerCharge01_) * tunScale;
        const float shooterCap = std::max(tuning_.ballMaxSpeedMps, launchMax * 1.15f);
        const float vy = -std::min(shooterCap, rawSpeed);
        shooterBall->body->SetAwake(true);
        shooterBall->body->SetAngularVelocity(0.0f);
        shooterBall->body->SetLinearVelocity(b2Vec2(0.0f, vy));
        plungerCharge01_ = 0.0f;
    } else {
        plungerCharge01_ = 0.0f;
    }
    prevPlungerHeld_ = input.plungerHeld;
}

void PinballWorld::updateNudge(float dtSec, const PinballInput& input, EventBus& bus) {
    nudgeHeat_ = std::max(0.0f, nudgeHeat_ - dtSec * 0.85f);
    nudgeCooldown_ = std::max(0.0f, nudgeCooldown_ - dtSec);

    const float mag = std::hypot(input.nudgeX, input.nudgeY);
    if (tilted_ || mag < 0.25f || nudgeCooldown_ > 0.0f) return;

    const float nx = input.nudgeX / mag, ny = input.nudgeY / mag;
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        if (!balls_[i].active || !balls_[i].body || balls_[i].captured ||
            balls_[i].onRail || balls_[i].rescuing) continue;
        const float mScale = massScaleForBall(balls_[i], 0.70f, 3.0f);
        balls_[i].body->SetAwake(true);
        balls_[i].body->ApplyLinearImpulseToCenter(b2Vec2(nx * tuning_.nudgeImpulseNs * mScale, ny * tuning_.nudgeImpulseNs * mScale), true);
    }

    nudgeCooldown_ = 0.18f; nudgeHeat_ += 1.0f;
    if (nudgeHeat_ >= 2.6f) {
        tilted_ = true; lightShow_.triggerFlash(LedColor::Crimson, 0.45f);
        bus.push({EventType::TiltTriggered, table_->centerlineX, 200.0f, 1.0f, 0, 0});
    } else {
        lightShow_.triggerFlash(LedColor::Amber, 0.15f);
        bus.push({EventType::NudgeWarn, table_->centerlineX, 220.0f, 0.8f, 0, 0});
    }
}

void PinballWorld::updateMovingObstacles(float dtSec) {
    if (!table_ || dtSec <= 0.00001f) return;
    if (arenaRetract01_ >= kArenaRetractMaskThreshold) {
        for (int i = 0; i < table_->movingObstacleCount && i < data::kMaxMovingObstacles; ++i) {
            movingObstacleSnaps_[i].flashTimer = std::max(0.0f, movingObstacleSnaps_[i].flashTimer - dtSec);
            movingObstacleSnaps_[i].recoil01 = std::max(0.0f, movingObstacleSnaps_[i].recoil01 - dtSec * 6.0f);
            movingObstacleCooldowns_[i] = std::max(0.0f, movingObstacleCooldowns_[i] - dtSec);
            if (movingObstacleBodies_[i]) movingObstacleBodies_[i]->SetLinearVelocity(b2Vec2_zero);
        }
        return;
    }
    simTimeSec_ += dtSec;
    for (int i = 0; i < table_->movingObstacleCount && i < data::kMaxMovingObstacles; ++i) {
        movingObstacleSnaps_[i].flashTimer = std::max(0.0f, movingObstacleSnaps_[i].flashTimer - dtSec);
        movingObstacleSnaps_[i].recoil01 = std::max(0.0f, movingObstacleSnaps_[i].recoil01 - dtSec * 6.0f);
        movingObstacleCooldowns_[i] = std::max(0.0f, movingObstacleCooldowns_[i] - dtSec);
        b2Body* body = movingObstacleBodies_[i];
        if (!body) continue;
        const auto& mo = table_->movingObstacles[i];
        const float u = 0.5f - 0.5f * std::cos(simTimeSec_ * mo.speedRadPerSec + mo.phaseOffset);
        const float txPx = mo.startPx.x + (mo.endPx.x - mo.startPx.x) * u;
        const float tyPx = mo.startPx.y + (mo.endPx.y - mo.startPx.y) * u;
        const b2Vec2 cur = body->GetPosition();
        const b2Vec2 dst(cfg::pxToM(txPx), cfg::pxToM(tyPx));
        body->SetLinearVelocity(b2Vec2((dst.x - cur.x) / dtSec, (dst.y - cur.y) / dtSec));
    }
}

void PinballWorld::step(float dtSec, const PinballInput& input, EventBus& bus, Rng& rng) {
    if (!world_ || !table_) return;

    const float arenaTarget = bossArenaActive_ ? 1.0f : 0.0f;
    const float arenaDelta = dtSec / kArenaRetractDurationSec;
    if (arenaRetract01_ < arenaTarget) {
        arenaRetract01_ = std::min(arenaTarget, arenaRetract01_ + arenaDelta);
    } else if (arenaRetract01_ > arenaTarget) {
        arenaRetract01_ = std::max(arenaTarget, arenaRetract01_ - arenaDelta);
    }
    const bool shouldBeRetracted = (arenaRetract01_ >= kArenaRetractMaskThreshold);
    if (shouldBeRetracted != arenaFixturesRetracted_) {
        syncArenaFixtures(shouldBeRetracted);
    }

    for (int i = 0; i < table_->bumperCount; ++i) {
        bumperSnaps_[i].flashTimer = std::max(0.0f, bumperSnaps_[i].flashTimer - dtSec);
        bumperSnaps_[i].recoil01 = std::max(0.0f, bumperSnaps_[i].recoil01 - dtSec * 6.5f);
        bumperCooldowns_[i] = std::max(0.0f, bumperCooldowns_[i] - dtSec);
    }
    for (int i = 0; i < table_->slingshotCount; ++i) {
        slingshotSnaps_[i].flashTimer = std::max(0.0f, slingshotSnaps_[i].flashTimer - dtSec);
        slingCooldowns_[i] = std::max(0.0f, slingCooldowns_[i] - dtSec);
    }
    for (int i = 0; i < table_->gearCount; ++i) {
        if (!(shouldBeRetracted && shouldRetractGear(i))) {
            gearSnaps_[i].angleRad += table_->gears[i].angularVelRadPerSec * dtSec;
        }
        gearSnaps_[i].flashTimer = std::max(0.0f, gearSnaps_[i].flashTimer - dtSec);
        gearCooldowns_[i] = std::max(0.0f, gearCooldowns_[i] - dtSec);
    }
    warpFlashTimer_[0] = std::max(0.0f, warpFlashTimer_[0] - dtSec);
    warpFlashTimer_[1] = std::max(0.0f, warpFlashTimer_[1] - dtSec);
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
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        flipperHitCooldown_[i] = std::max(0.0f, flipperHitCooldown_[i] - dtSec);
    }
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
    updateMovingObstacles(dtSec);

    const float subDt = dtSec / static_cast<float>(cfg::kPhysicsSubSteps);
    const float playMaxSpeed = tuning_.ballMaxSpeedMps;
    const float climbM = cfg::pxToM(std::max(280.0f, table_->plungerSpawnPx.y - 6.0f));
    const float gWorld = world_ ? std::max(6.0f, world_->GetGravity().y) : std::max(6.0f, tuning_.gravityMps2);
    const float shooterMaxSpeed = std::max(playMaxSpeed, std::sqrt(2.0f * gWorld * climbM) * 1.65f);
    for (int sub = 0; sub < cfg::kPhysicsSubSteps; ++sub) {
        world_->Step(subDt, cfg::kBox2DVelIters, cfg::kBox2DPosIters);
        processPendingHits(bus, rng);
        for (int i = 0; i < cfg::kMaxBalls; ++i) {
            if (!balls_[i].active || !balls_[i].body || balls_[i].captured ||
                balls_[i].onRail || balls_[i].rescuing) continue;
            const float cap = balls_[i].inPlayfield ? playMaxSpeed : shooterMaxSpeed;
            const float capSq = cap * cap;
            b2Vec2 vel = balls_[i].body->GetLinearVelocity();
            const float spdSq = vel.LengthSquared();
            if (spdSq > capSq && spdSq > 0.0001f) {
                vel *= (cap / std::sqrt(spdSq));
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
    const bool buildWire = tuning_.showWireframes;
    if (buildWire) {
        circleFixtures_.resize(staticCircleCount_);
        polygonFixtures_.resize(staticPolyCount_);
    }

    for (int i = 0; i < table_->movingObstacleCount && i < data::kMaxMovingObstacles; ++i) {
        b2Body* body = movingObstacleBodies_[i];
        if (!body) continue;
        const b2Vec2 pos = body->GetPosition();
        movingObstacleSnaps_[i].xPx = cfg::mToPx(pos.x);
        movingObstacleSnaps_[i].yPx = cfg::mToPx(pos.y);
        if (buildWire) {
            circleFixtures_.push_back({movingObstacleSnaps_[i].xPx, movingObstacleSnaps_[i].yPx,
                                       movingObstacleSnaps_[i].radiusPx,
                                       static_cast<uint8_t>(WireKind::MovingObstacle)});
        }
    }

    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        const BallSlot& bs = balls_[i];
        BallSnapshot& snap = ballSnaps_[i];
        snap.active = bs.active;
        snap.type = bs.type;
        snap.radiusPx = bs.radiusPx;
        snap.captured = bs.captured;
        snap.inPlayfield = bs.inPlayfield;
        snap.onRail = bs.onRail;
        snap.activeRampIdx = static_cast<int8_t>(bs.activeRampIdx);
        snap.railProgress = bs.railProgress;
        snap.rescuing = bs.rescuing;
        snap.rescueProgress01 = bs.rescuing
            ? std::max(0.0f, std::min(1.0f, 1.0f - (bs.rescueTimer / kRescueDurationSec)))
            : 0.0f;
        snap.visualContentSpriteIdx = bs.visualContentSpriteIdx;
        snap.visualStarterBallId = bs.visualStarterBallId;
        if (!bs.active || !bs.body) continue;

        const b2Vec2 pos = bs.body->GetPosition();
        const b2Vec2 vel = bs.body->GetLinearVelocity();
        snap.xPx = cfg::mToPx(pos.x);
        snap.yPx = cfg::mToPx(pos.y);
        snap.vxPx = cfg::mToPx(vel.x);
        snap.vyPx = cfg::mToPx(vel.y);
        pushTrailSample(snap, snap.xPx, snap.yPx);
        if (buildWire) {
            circleFixtures_.push_back({snap.xPx, snap.yPx, snap.radiusPx, static_cast<uint8_t>(WireKind::Ball)});
        }
    }

    for (int i = 0; i < flipperCount_; ++i) {
        const FlipperSlot& fl = flippers_[i];
        if (!fl.body || !fl.fixture) continue;
        const b2Transform xf = fl.body->GetTransform();
        flipperSnaps_[i].pivotXPx = cfg::mToPx(xf.p.x);
        flipperSnaps_[i].pivotYPx = cfg::mToPx(xf.p.y);
        flipperSnaps_[i].angleRad = fl.body->GetAngle();
        if (!buildWire) continue;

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

}
