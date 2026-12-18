#include "core/pinball_world.h"

#include <algorithm>
#include <cmath>

namespace core {

void PinballWorld::ContactListener::PreSolve(b2Contact* contact, const b2Manifold*) {
    b2Fixture* fA = contact->GetFixtureA();
    b2Fixture* fB = contact->GetFixtureB();
    if (!fA || !fB || !owner_ || !owner_->table_) return;

    const FixtureKind kA = unpackFixtureKind(fA->GetUserData().pointer);
    const FixtureKind kB = unpackFixtureKind(fB->GetUserData().pointer);
    b2Fixture* ballFix = (kA == FixtureKind::Ball) ? fA : ((kB == FixtureKind::Ball) ? fB : nullptr);
    b2Fixture* otherFix = (ballFix == fA) ? fB : fA;
    if (!ballFix || !otherFix) return;

    const FixtureKind otherKind = unpackFixtureKind(otherFix->GetUserData().pointer);
    if (otherKind == FixtureKind::OneWayGate) {
        const int ballIdx = unpackFixtureIndex(ballFix->GetUserData().pointer);
        if (ballIdx >= 0 && ballIdx < cfg::kMaxBalls && !owner_->balls_[ballIdx].inPlayfield) {
            contact->SetEnabled(false);
        }
    } else if (otherKind == FixtureKind::AlcoveGate) {
        const int holeIdx = unpackFixtureIndex(otherFix->GetUserData().pointer);
        if (holeIdx >= 0 && holeIdx < owner_->table_->holeCount) {
            const auto& h = owner_->table_->holes[holeIdx];
            const float ballYPx = cfg::mToPx(ballFix->GetBody()->GetPosition().y);
            const float gateMidY = 0.5f * (h.gateA.y + h.gateB.y);
            if (ballYPx < gateMidY && ballFix->GetBody()->GetLinearVelocity().y >= -0.5f) {
                contact->SetEnabled(false);
            }
        }
    }
}

void PinballWorld::ContactListener::BeginContact(b2Contact* contact) {
    if (!owner_ || owner_->pendingHitCount_ >= kMaxPendingHits) return;

    b2Fixture* fA = contact->GetFixtureA();
    b2Fixture* fB = contact->GetFixtureB();
    if (!fA || !fB) return;

    const FixtureKind kA = unpackFixtureKind(fA->GetUserData().pointer);
    const FixtureKind kB = unpackFixtureKind(fB->GetUserData().pointer);
    b2Fixture* ballFix = nullptr;
    b2Fixture* otherFix = nullptr;
    if (kA == FixtureKind::Ball && kB != FixtureKind::Ball) {
        ballFix = fA; otherFix = fB;
    } else if (kB == FixtureKind::Ball && kA != FixtureKind::Ball) {
        ballFix = fB; otherFix = fA;
    } else {
        return;
    }

    const int ballIdx = unpackFixtureIndex(ballFix->GetUserData().pointer);
    const uintptr_t otherPtr = otherFix->GetUserData().pointer;
    const FixtureKind kind = unpackFixtureKind(otherPtr);
    const int targetIdx = unpackFixtureIndex(otherPtr);

    HitKind hitKind{};
    if (kind == FixtureKind::Bumper) hitKind = HitKind::Bumper;
    else if (kind == FixtureKind::Slingshot) {
        if (targetIdx < 0 || targetIdx >= owner_->table_->slingshotCount) return;
        const auto& sling = owner_->table_->slingshots[targetIdx];
        const b2Vec2 pos = ballFix->GetBody()->GetPosition();
        const float ex = sling.kickerB.x - sling.kickerA.x;
        const float ey = sling.kickerB.y - sling.kickerA.y;
        const float fnx = sling.isRight ? -ey : ey;
        const float fny = sling.isRight ? ex : -ex;
        const float dx = cfg::mToPx(pos.x) - 0.5f * (sling.kickerA.x + sling.kickerB.x);
        const float dy = cfg::mToPx(pos.y) - 0.5f * (sling.kickerA.y + sling.kickerB.y);
        if (dx * fnx + dy * fny <= 0.0f) return;
        hitKind = HitKind::Slingshot;
    } else if (kind == FixtureKind::Spinner) hitKind = HitKind::Spinner;
    else if (kind == FixtureKind::Hole) hitKind = HitKind::Hole;
    else if (kind == FixtureKind::Rollover) hitKind = HitKind::Rollover;
    else if (kind == FixtureKind::DropTarget) hitKind = HitKind::DropTarget;
    else if (kind == FixtureKind::RampEntry) hitKind = HitKind::RampEntry;
    else if (kind == FixtureKind::Kickback) hitKind = HitKind::Kickback;
    else return;

    owner_->pendingHits_[owner_->pendingHitCount_++] = {hitKind, ballIdx, targetIdx};
}

void PinballWorld::updateFlippers(const PinballInput& input, EventBus& bus) {
    const bool held[2] = { !tilted_ && input.leftFlipper, !tilted_ && input.rightFlipper };
    const data::FlipperDef fDefs[2] = {table_->leftFlipper, table_->rightFlipper};

    for (int i = 0; i < 2; ++i) {
        FlipperSlot& fl = flippers_[i];
        if (!fl.joint || !fl.body) continue;
        const float upMag = std::fabs(tuning_.flipperUpRadPerSec) * flipperSpeedScale_;
        const float downMag = std::fabs(tuning_.flipperDownRadPerSec);
        fl.body->SetAwake(true);
        fl.joint->SetMaxMotorTorque(tuning_.flipperMaxTorqueNm * kFlipperTorqueScale);
        fl.joint->SetMotorSpeed((i == 0) ? (held[0] ? -upMag : downMag) : (held[1] ? upMag : -downMag));

        if (!tilted_ && held[i] != fl.prevPressed) {
            if (held[i] && table_->rolloverCount == 3) {
                if (i == 0) {
                    const bool tmp = rolloverLit_[0];
                    rolloverLit_[0] = rolloverLit_[1]; rolloverLit_[1] = rolloverLit_[2]; rolloverLit_[2] = tmp;
                } else {
                    const bool tmp = rolloverLit_[2];
                    rolloverLit_[2] = rolloverLit_[1]; rolloverLit_[1] = rolloverLit_[0]; rolloverLit_[0] = tmp;
                }
            }
            bus.push({held[i] ? EventType::FlipperUp : EventType::FlipperDown,
                      fDefs[i].pivotPx.x, fDefs[i].pivotPx.y, 1.0f, 0, static_cast<uint8_t>(i)});
        }
        fl.prevPressed = held[i];
        flipperSnaps_[i].pressed = held[i];
    }
}

void PinballWorld::clampBallVelocity(int ballIdx, float maxSpeedMps) {
    if (ballIdx < 0 || ballIdx >= cfg::kMaxBalls || maxSpeedMps <= 0.1f) return;
    BallSlot& bs = balls_[ballIdx];
    if (!bs.active || !bs.body || bs.captured || bs.onRail || bs.rescuing) return;
    b2Vec2 vel = bs.body->GetLinearVelocity();
    const float spd = vel.Length();
    if (spd > maxSpeedMps && spd > 0.0001f) {
        vel *= (maxSpeedMps / spd);
        bs.body->SetLinearVelocity(vel);
    }
}

void PinballWorld::boostBallVelocity(int ballIdx, float dirX, float dirY, float impulseNs, float maxSpeedFrac) {
    if (ballIdx < 0 || ballIdx >= cfg::kMaxBalls) return;
    BallSlot& bs = balls_[ballIdx];
    if (!bs.active || !bs.body || bs.captured || bs.onRail || bs.rescuing) return;
    bs.body->SetAwake(true);
    bs.body->ApplyLinearImpulseToCenter(b2Vec2(dirX * impulseNs, dirY * impulseNs), true);
    const float cap = tuning_.ballMaxSpeedMps * std::max(0.25f, std::min(1.0f, maxSpeedFrac));
    clampBallVelocity(ballIdx, cap);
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
        const float rawSpeed = (14.5f + 7.0f * plungerCharge01_) * tunScale;
        const float vy = -std::min(tuning_.ballMaxSpeedMps, rawSpeed);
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
        balls_[i].body->SetAwake(true);
        balls_[i].body->ApplyLinearImpulseToCenter(
            b2Vec2(nx * tuning_.nudgeImpulseNs, ny * tuning_.nudgeImpulseNs), true);
    }

    nudgeCooldown_ = 0.18f;
    nudgeHeat_ += 1.0f;
    if (nudgeHeat_ >= 2.6f) {
        tilted_ = true;
        lightShow_.triggerFlash(LedColor::Crimson, 0.45f);
        bus.push({EventType::TiltTriggered, table_->centerlineX, 200.0f, 1.0f, 0, 0});
    } else {
        lightShow_.triggerFlash(LedColor::Amber, 0.15f);
        bus.push({EventType::NudgeWarn, table_->centerlineX, 220.0f, 0.8f, 0, 0});
    }
}

void PinballWorld::processPendingHits(EventBus& bus, Rng& rng) {
    for (int h = 0; h < pendingHitCount_; ++h) {
        const PendingHit& hit = pendingHits_[h];
        if (hit.ballIndex < 0 || hit.ballIndex >= cfg::kMaxBalls) continue;
        BallSlot& bs = balls_[hit.ballIndex];
        if (!bs.active || !bs.body || bs.captured || bs.onRail || bs.rescuing) continue;

        if (hit.kind == HitKind::Bumper && hit.targetIndex >= 0 && hit.targetIndex < table_->bumperCount) {
            if (tilted_ || bumperCooldowns_[hit.targetIndex] > 0.0f) continue;
            const auto& b = table_->bumpers[hit.targetIndex];
            const b2Vec2 bPos = bs.body->GetPosition();
            float dx = cfg::mToPx(bPos.x) - b.posPx.x, dy = cfg::mToPx(bPos.y) - b.posPx.y;
            float len = std::hypot(dx, dy);
            if (len < 0.001f) { dx = 0.0f; dy = -1.0f; len = 1.0f; }
            if (dy / len > 0.85f && std::fabs(dx / len) < 0.25f) {
                dx += ((dx >= 0.0f) ? 0.34f : -0.34f) * len;
                len = std::hypot(dx, dy);
            }
            const bool frenzy = (comboCount_ >= 4);
            const float imp = tuning_.bumperImpulseNs * (frenzy ? 0.78f : 1.0f);
            float ix = dx / len + rng.rangeFloat(-0.04f, 0.04f);
            float iy = dy / len + rng.rangeFloat(-0.04f, 0.04f);
            if (frenzy) {
                ix += (dx >= 0.0f) ? 0.10f : -0.10f;
                iy += 0.12f;
            }
            bs.body->ApplyLinearImpulseToCenter(b2Vec2(ix * imp, iy * imp), true);
            bumperCooldowns_[hit.targetIndex] = 0.075f;
            bumperSnaps_[hit.targetIndex].flashTimer = 0.18f;
            bumperSnaps_[hit.targetIndex].recoil01 = 1.0f;
            ++comboCount_;
            comboDecayTimer_ = 3.2f;
            lightShow_.triggerFlash(b.isAmber ? LedColor::Amber : LedColor::Cyan, 0.14f);
            const uint8_t tag = b.isAmber ? 1 : 0;
            bus.push({EventType::BumperHit, b.posPx.x, b.posPx.y, 1.0f, comboCount_, tag});
            bus.push({EventType::ComboStep, b.posPx.x, b.posPx.y, 1.0f, comboCount_, tag});
            if (comboCount_ >= 5 && inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
        } else if (hit.kind == HitKind::Slingshot && hit.targetIndex >= 0 && hit.targetIndex < table_->slingshotCount) {
            if (tilted_ || slingCooldowns_[hit.targetIndex] > 0.0f) continue;
            const auto& s = table_->slingshots[hit.targetIndex];
            b2Vec2 vel = bs.body->GetLinearVelocity();
            if (vel.y > 0.0f) vel.y *= 0.25f;
            vel.x *= 0.5f;
            bs.body->SetLinearVelocity(vel);
            bs.body->ApplyLinearImpulseToCenter(
                b2Vec2(s.kickerNormal.x * tuning_.slingshotImpulseNs,
                       s.kickerNormal.y * tuning_.slingshotImpulseNs), true);
            slingCooldowns_[hit.targetIndex] = 0.08f;
            slingshotSnaps_[hit.targetIndex].flashTimer = 0.16f;
            bus.push({EventType::SlingshotHit, 0.5f * (s.kickerA.x + s.kickerB.x),
                      0.5f * (s.kickerA.y + s.kickerB.y), 1.0f, hit.targetIndex, static_cast<uint8_t>(s.isRight ? 1 : 0)});
        } else if (hit.kind == HitKind::Spinner) {
            if (spinnerCooldown_ > 0.0f) continue;
            spinnerVelRadPerSec_ = std::min(48.0f, spinnerVelRadPerSec_ + std::max(8.0f, bs.body->GetLinearVelocity().Length() * 2.2f));
            spinnerCooldown_ = 0.08f;
            bus.push({EventType::SpinnerTick, table_->spinner.centerPx.x, table_->spinner.centerPx.y, 0.9f, 1, 0});
        } else if (hit.kind == HitKind::RampEntry && table_->ramp.enabled) {
            if (!bs.inPlayfield || bs.railCooldown > 0.0f) continue;
            const b2Vec2 vel = bs.body->GetLinearVelocity();
            if (vel.y > table_->ramp.minEntryVyMps) continue;
            const float railLen = data::wireformRampLengthPx(table_->ramp);
            const float speedPx = std::max(250.0f, std::min(390.0f, cfg::mToPx(vel.Length()) * 0.78f));
            bs.onRail = true;
            bs.railProgress = 0.0f;
            bs.railSpeedU = speedPx / railLen;
            bs.railTickStep = 0;
            bs.stuckSec = 0.0f;
            bs.body->SetLinearVelocity(b2Vec2_zero);
            bs.body->SetAngularVelocity(0.0f);
            bs.body->SetTransform(b2Vec2(cfg::pxToM(table_->ramp.pts[0].x), cfg::pxToM(table_->ramp.pts[0].y)), 0.0f);
            bs.body->SetEnabled(false);
            bus.push({EventType::UiClick, table_->ramp.entryCenterPx.x, table_->ramp.entryCenterPx.y, 1.0f, 0, 3});
        } else if (hit.kind == HitKind::Rollover && hit.targetIndex >= 0 && hit.targetIndex < table_->rolloverCount) {
            if (rolloverCooldowns_[hit.targetIndex] > 0.0f) continue;
            rolloverCooldowns_[hit.targetIndex] = 0.28f;
            const auto& r = table_->rollovers[hit.targetIndex];
            if (!rolloverLit_[hit.targetIndex]) {
                rolloverLit_[hit.targetIndex] = true;
                bus.push({EventType::BarrierHit, r.centerPx.x, r.centerPx.y, 0.8f, rolloverLitCount(), 2});
                bus.push({EventType::UiClick, r.centerPx.x, r.centerPx.y, 0.8f, hit.targetIndex, 2});
            }
            if (rolloverLitCount() == table_->rolloverCount) {
                for (int rIdx = 0; rIdx < table_->rolloverCount; ++rIdx) rolloverLit_[rIdx] = false;
                comboCount_ += 2;
                comboDecayTimer_ = 4.5f;
                lightShow_.triggerFlash(LedColor::Cyan, 0.30f);
                bus.push({EventType::ComboStep, table_->centerlineX, 66.0f, 1.1f, comboCount_, 2});
                if (inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
                raiseCenterPost(12.0f, bus);
                kickbackArmed_ = true;
            }
        } else if (hit.kind == HitKind::DropTarget && hit.targetIndex >= 0 && hit.targetIndex < table_->dropTargetCount) {
            if (tilted_ || dropTargetDown_[hit.targetIndex]) continue;
            dropTargetDown_[hit.targetIndex] = true;
            setDropTargetActive(hit.targetIndex, false);
            const auto& dt = table_->dropTargets[hit.targetIndex];
            bs.body->ApplyLinearImpulseToCenter(b2Vec2(dt.normal.x * 1.6f, dt.normal.y * 1.6f), true);
            ++comboCount_;
            comboDecayTimer_ = 3.5f;
            if (comboCount_ >= 5 && inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
            const int downCount = dropTargetsDownCount();
            bus.push({EventType::BarrierHit, dt.centerPx.x, dt.centerPx.y, 1.0f, downCount, 1});
            bus.push({EventType::UiClick, dt.centerPx.x, dt.centerPx.y, 0.9f, hit.targetIndex, 1});
            if (downCount == table_->dropTargetCount) {
                dropResetTimer_ = 1.5f;
                lightShow_.triggerFlash(LedColor::Amber, 0.35f);
                bus.push({EventType::ComboStep, dt.centerPx.x + 12.0f, dt.centerPx.y, 1.1f, comboCount_, 1});
                unlockAlcove(0, bus);
                raiseCenterPost(12.0f, bus);
            }
        } else if (hit.kind == HitKind::Hole && hit.targetIndex >= 0 && hit.targetIndex < table_->holeCount) {
            if (!alcoveUnlocked_[hit.targetIndex] || bs.holeCooldown > 0.0f) continue;
            const auto& hole = table_->holes[hit.targetIndex];
            bs.captured = true;
            bs.capturedHoleIdx = hit.targetIndex;
            bs.captureTimer = 0.45f;
            bs.stuckSec = 0.0f;
            bs.body->SetLinearVelocity(b2Vec2_zero);
            bs.body->SetAngularVelocity(0.0f);
            bs.body->SetTransform(b2Vec2(cfg::pxToM(hole.posPx.x), cfg::pxToM(hole.posPx.y)), 0.0f);
            bs.body->SetEnabled(false);
            bus.push({EventType::HoleCaptured, hole.posPx.x, hole.posPx.y, 1.0f,
                      hit.targetIndex, static_cast<uint8_t>(hole.kind)});
        } else if (hit.kind == HitKind::Kickback) {
            if (tilted_ || !kickbackArmed_ || kickbackCooldown_ > 0.0f || !bs.inPlayfield) continue;
            if (bs.body->GetLinearVelocity().y <= -2.0f) continue;
            bs.body->SetAwake(true);
            bs.body->SetLinearVelocity(b2Vec2(0.8f, -18.5f));
            kickbackArmed_ = false;
            kickbackCooldown_ = 0.45f;
            kickbackFlashTimer_ = 0.35f;
            lightShow_.triggerFlash(LedColor::Cyan, 0.25f);
            bus.push({EventType::SlingshotHit, table_->kickbackCenterPx.x, table_->kickbackCenterPx.y, 1.2f, 0, 2});
        }
    }
    pendingHitCount_ = 0;
}

void PinballWorld::updateHolesAndDrains(float dtSec, EventBus& bus, Rng& rng) {
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        BallSlot& bs = balls_[i];
        if (!bs.active || !bs.body) continue;
        bs.holeCooldown = std::max(0.0f, bs.holeCooldown - dtSec);
        bs.railCooldown = std::max(0.0f, bs.railCooldown - dtSec);

        if (bs.rescuing) {
            bs.rescueTimer -= dtSec;
            const float rawT = std::max(0.0f, std::min(1.0f, 1.0f - (bs.rescueTimer / kRescueDurationSec)));
            const float easeT = rawT * rawT * (3.0f - 2.0f * rawT);
            const data::CubicBezier arc{
                bs.rescueStartPx, {bs.rescueStartPx.x + 28.0f, 286.0f},
                {table_->plungerSpawnPx.x, 264.0f}, table_->plungerSpawnPx, 1
            };
            const data::Vec2 p = data::evalCubicBezier(arc, easeT);
            bs.body->SetTransform(b2Vec2(cfg::pxToM(p.x), cfg::pxToM(p.y)), 0.0f);
            if (bs.rescueTimer <= 0.0f) {
                bs.rescuing = false;
                bs.inPlayfield = false;
                bs.holeCooldown = 0.60f;
                bs.stuckSec = 0.0f;
                bs.body->SetTransform(b2Vec2(cfg::pxToM(table_->plungerSpawnPx.x), cfg::pxToM(table_->plungerSpawnPx.y)), 0.0f);
                bs.body->SetLinearVelocity(b2Vec2_zero);
                bs.body->SetAngularVelocity(0.0f);
                bs.body->SetEnabled(true);
                bs.body->SetAwake(true);
                bus.push({EventType::UiClick, table_->plungerSpawnPx.x, table_->plungerSpawnPx.y, 0.9f, i, 4});
            }
            continue;
        }

        if (bs.onRail) {
            bs.railProgress += bs.railSpeedU * dtSec;
            const int stepIdx = static_cast<int>(bs.railProgress * 4.0f);
            const data::Vec2 p = data::evalWireformRamp(table_->ramp, std::min(1.0f, bs.railProgress));
            bs.body->SetTransform(b2Vec2(cfg::pxToM(p.x), cfg::pxToM(p.y)), 0.0f);
            if (stepIdx > bs.railTickStep && stepIdx < 4) {
                bs.railTickStep = stepIdx;
                bus.push({EventType::SpinnerTick, p.x, p.y, 0.55f, 1, 1});
            }
            if (bs.railProgress >= 1.0f) {
                bs.onRail = false;
                bs.railProgress = 0.0f;
                bs.railCooldown = 0.85f;
                bs.stuckSec = 0.0f;
                bs.body->SetEnabled(true);
                bs.body->SetAwake(true);
                bs.body->SetLinearVelocity(b2Vec2(table_->ramp.exitVxMps, table_->ramp.exitVyMps));
                ++rampClearedCount_;
                ++comboCount_;
                comboDecayTimer_ = 4.5f;
                if (comboCount_ >= 5 && inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
                lightShow_.triggerFlash(LedColor::Cyan, 0.28f);
                bus.push({EventType::RampCleared, p.x, p.y, 1.0f, comboCount_, 0});
            }
            continue;
        }

        if (bs.captured) {
            bs.captureTimer -= dtSec;
            if (bs.captureTimer <= 0.0f) {
                const int holeIdx = bs.capturedHoleIdx;
                const auto& hole = table_->holes[holeIdx];
                if (hole.kind == data::HoleKind::Multiball && inPlayfieldBallCount() <= 1) {
                    if (lockedBalls_ == 0) {
                        lockedBalls_ = 1;
                        destroyBallSlot(i);
                        if (!hasBallInShooter()) spawnBallInShooter(BallType::Silver);
                        lightShow_.triggerFlash(LedColor::Violet, 0.38f);
                        bus.push({EventType::HoleEjected, hole.posPx.x, hole.posPx.y, 1.1f,
                                  1, static_cast<uint8_t>(hole.kind)});
                    } else {
                        lockedBalls_ = 0;
                        alcoveUnlocked_[holeIdx] = false;
                        updateAlcoveGate(holeIdx);
                        bs.captured = false;
                        bs.capturedHoleIdx = -1;
                        bs.holeCooldown = 0.70f;
                        bs.stuckSec = 0.0f;
                        bs.body->SetEnabled(true);
                        bs.body->SetAwake(true);
                        bs.body->SetLinearVelocity(b2Vec2(hole.ejectVxMps, hole.ejectVyMps));
                        if (activeBallCount() < cfg::kMaxBalls) {
                            spawnPlayfieldBall(hole.posPx.x, hole.posPx.y + 25.0f, -3.4f, 9.6f, BallType::Volt, false);
                        }
                        if (activeBallCount() < cfg::kMaxBalls) {
                            spawnPlayfieldBall(table_->kickoutSpawnPx.x, table_->kickoutSpawnPx.y,
                                               2.6f, 7.8f, BallType::Volt, false);
                        }
                        lightShow_.triggerFlash(LedColor::Violet, 0.55f);
                        bus.push({EventType::HoleEjected, hole.posPx.x, hole.posPx.y, 1.3f,
                                  2, static_cast<uint8_t>(hole.kind)});
                    }
                    continue;
                }
                if (hole.kind == data::HoleKind::Multiball) {
                    alcoveUnlocked_[holeIdx] = false;
                    updateAlcoveGate(holeIdx);
                }
                bs.captured = false;
                bs.capturedHoleIdx = -1;
                bs.holeCooldown = 0.60f;
                bs.stuckSec = 0.0f;
                bs.body->SetEnabled(true);
                bs.body->SetAwake(true);
                bs.body->SetLinearVelocity(b2Vec2(hole.ejectVxMps + rng.rangeFloat(-0.30f, 0.30f),
                                                  hole.ejectVyMps + rng.rangeFloat(-0.20f, 0.20f)));
                bus.push({EventType::HoleEjected, hole.posPx.x, hole.posPx.y, 1.0f,
                          0, static_cast<uint8_t>(hole.kind)});
            }
            continue;
        }

        const float xPx = cfg::mToPx(bs.body->GetPosition().x);
        const float yPx = cfg::mToPx(bs.body->GetPosition().y);
        if (!bs.inPlayfield && xPx < table_->shooterExitXPx) {
            bs.inPlayfield = true;
            bs.stuckSec = 0.0f;
            if (ballSaveArmed_ && tuning_.ballSaveSec > 0.0f) {
                ballSaveTimer_ = std::max(ballSaveTimer_, tuning_.ballSaveSec);
                ballSaveArmed_ = false;
            }
        }

        if (bs.inPlayfield) {
            if (bs.body->GetLinearVelocity().Length() < 0.25f) {
                bs.stuckSec += dtSec;
                if (bs.stuckSec > 1.2f) {
                    float dx = table_->centerlineX - xPx, dy = 260.0f - yPx;
                    float len = std::max(1.0f, std::hypot(dx, dy));
                    bs.body->SetAwake(true);
                    bs.body->SetLinearVelocity(b2Vec2((dx / len) * 6.0f, (dy / len) * 6.0f));
                    bs.stuckSec = 0.0f;
                }
            } else {
                bs.stuckSec = 0.0f;
            }
        }

        if (yPx > table_->drainYPx) {
            int inPlayfieldRemaining = 0;
            for (int j = 0; j < cfg::kMaxBalls; ++j) {
                if (j != i && balls_[j].active && balls_[j].inPlayfield) ++inPlayfieldRemaining;
            }
            const bool canSave = tuning_.godModeNoDrain ||
                                 (bs.canBallSave && inPlayfieldRemaining == 0 && ballSaveTimer_ > 0.0f && !tilted_);
            if (canSave && !hasBallInShooter()) {
                bs.rescuing = true;
                bs.rescueTimer = kRescueDurationSec;
                bs.rescueStartPx = {xPx, table_->drainYPx - 6.0f};
                bs.inPlayfield = false;
                bs.onRail = false;
                bs.stuckSec = 0.0f;
                bs.body->SetLinearVelocity(b2Vec2_zero);
                bs.body->SetAngularVelocity(0.0f);
                bs.body->SetEnabled(false);
                lightShow_.triggerFlash(LedColor::Cyan, 0.35f);
                bus.push({EventType::BallSaved, xPx, table_->drainYPx - 16.0f, 1.0f, i, 0});
            } else if (canSave) {
                bs.body->SetTransform(b2Vec2(cfg::pxToM(table_->kickoutSpawnPx.x), cfg::pxToM(table_->kickoutSpawnPx.y)), 0.0f);
                bs.body->SetLinearVelocity(b2Vec2(rng.rangeFloat(-2.4f, 2.4f), 4.5f));
                bs.body->SetAngularVelocity(0.0f);
                bs.inPlayfield = true;
                bs.holeCooldown = 0.60f;
                lightShow_.triggerFlash(LedColor::Cyan, 0.25f);
                bus.push({EventType::BallSaved, table_->kickoutSpawnPx.x, table_->kickoutSpawnPx.y, 1.0f, i, 0});
            } else {
                destroyBallSlot(i);
                bus.push({EventType::BallDrained, xPx, table_->drainYPx, 1.0f, i, 0});
                if (activeBallCount() == 0) {
                    tilted_ = false;
                    nudgeHeat_ = comboDecayTimer_ = ballSaveTimer_ = 0.0f;
                    ballSaveArmed_ = false;
                    comboCount_ = 0;
                    lockedBalls_ = 0;
                }
            }
        }
    }
}

} // namespace core

