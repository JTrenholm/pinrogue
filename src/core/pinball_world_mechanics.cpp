#include "core/pinball_world.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

void deflectAwayFromCenterDrain(float ballXPx, float ballYPx, float flipperYPx, float& dirX, float& dirY) {
    const float len = std::hypot(dirX, dirY);
    if (len < 0.0001f) return;
    float nx = dirX / len, ny = dirY / len;
    if (ny > 0.45f && ballYPx < flipperYPx) {
        const float projX = ballXPx + nx * ((flipperYPx - ballYPx) / ny);
        if (projX >= 96.0f && projX <= 142.0f) {
            const float side = (ballXPx < 119.0f) ? -1.0f
                             : ((ballXPx > 119.0f) ? 1.0f : ((nx >= 0.0f) ? 1.0f : -1.0f));
            nx = side * std::max(0.58f, std::fabs(nx));
            ny = std::min(ny, 0.66f);
            const float nlen = std::hypot(nx, ny);
            nx /= nlen;
            ny /= nlen;
        }
    }
    dirX = nx * len;
    dirY = ny * len;
}

}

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
            const float gx = 0.5f * (h.gateA.x + h.gateB.x);
            const float gy = 0.5f * (h.gateA.y + h.gateB.y);
            const float inx = h.posPx.x - gx;
            const float iny = h.posPx.y - gy;
            const b2Vec2 pos = ballFix->GetBody()->GetPosition();
            const float bx = cfg::mToPx(pos.x) - gx;
            const float by = cfg::mToPx(pos.y) - gy;
            const b2Vec2 vel = ballFix->GetBody()->GetLinearVelocity();
            const float inLen = std::max(1.0f, std::hypot(inx, iny));
            if (bx * inx + by * iny > 0.0f && (vel.x * inx + vel.y * iny) <= 0.5f * inLen) {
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
        const float ex = sling.kickerB.x - sling.kickerA.x, ey = sling.kickerB.y - sling.kickerA.y;
        const float fnx = sling.isRight ? -ey : ey, fny = sling.isRight ? ex : -ex;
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
    else if (kind == FixtureKind::GearHazard) hitKind = HitKind::GearHazard;
    else if (kind == FixtureKind::MovingObstacle) hitKind = HitKind::MovingObstacle;
    else if (kind == FixtureKind::Flipper) hitKind = HitKind::Flipper;
    else return;
    owner_->pendingHits_[owner_->pendingHitCount_++] = {hitKind, ballIdx, targetIdx};
}

void PinballWorld::updateFlippers(const PinballInput& input, EventBus& bus) {
    const bool leftIn = !tilted_ && input.leftFlipper;
    const bool rightIn = !tilted_ && input.rightFlipper;

    for (int i = 0; i < flipperCount_; ++i) {
        FlipperSlot& fl = flippers_[i];
        if (!fl.joint || !fl.body) continue;
        const data::FlipperDef fd = flipperDefAt(i);
        const bool isRight = fd.isRight;
        const bool held = isRight ? rightIn : leftIn;
        const float upMag = std::fabs(tuning_.flipperUpRadPerSec) * flipperSpeedScale_;
        const float downMag = std::fabs(tuning_.flipperDownRadPerSec);
        fl.body->SetAwake(true);
        fl.joint->SetMaxMotorTorque(tuning_.flipperMaxTorqueNm * kFlipperTorqueScale);
        fl.joint->SetMotorSpeed(isRight ? (held ? upMag : -downMag) : (held ? -upMag : downMag));

        if (!tilted_ && held != fl.prevPressed && i < 2) {
            if (held && table_->rolloverCount == 3) {
                if (i == 0) {
                    const bool tmp = rolloverLit_[0];
                    rolloverLit_[0] = rolloverLit_[1]; rolloverLit_[1] = rolloverLit_[2]; rolloverLit_[2] = tmp;
                } else {
                    const bool tmp = rolloverLit_[2];
                    rolloverLit_[2] = rolloverLit_[1]; rolloverLit_[1] = rolloverLit_[0]; rolloverLit_[0] = tmp;
                }
            }
            bus.push({held ? EventType::FlipperUp : EventType::FlipperDown,
                      fd.pivotPx.x, fd.pivotPx.y, 1.0f, 0, static_cast<uint8_t>(i)});
        }
        fl.prevPressed = held;
        flipperSnaps_[i].pressed = held;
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
    const float mScale = massScaleForBall(bs, 0.65f, 3.2f);
    bs.body->SetAwake(true);
    bs.body->ApplyLinearImpulseToCenter(b2Vec2(dirX * impulseNs * mScale, dirY * impulseNs * mScale), true);
    const float cap = tuning_.ballMaxSpeedMps * std::max(0.25f, std::min(1.0f, maxSpeedFrac));
    clampBallVelocity(ballIdx, cap);
}

void PinballWorld::launchBallVelocity(int ballIdx, float vxMps, float vyMps) {
    if (ballIdx < 0 || ballIdx >= cfg::kMaxBalls) return;
    BallSlot& bs = balls_[ballIdx];
    if (!bs.active || !bs.body || bs.captured || bs.onRail || bs.rescuing) return;
    bs.body->SetAwake(true);
    bs.body->SetLinearVelocity(b2Vec2(vxMps, vyMps));
    clampBallVelocity(ballIdx, tuning_.ballMaxSpeedMps * 0.95f);
}

void PinballWorld::fireKickback(BallSlot& bs, EventBus& bus) {
    const float yPx = std::min(cfg::mToPx(bs.body->GetPosition().y), table_->kickbackCenterPx.y + 8.0f);
    bs.body->SetTransform(b2Vec2(cfg::pxToM(table_->kickbackCenterPx.x), cfg::pxToM(yPx)), 0.0f);
    bs.body->SetAwake(true);
    bs.body->SetAngularVelocity(0.0f);
    bs.body->SetLinearVelocity(b2Vec2(0.0f, -20.5f));
    bs.stuckSec = 0.0f;
    bs.trapSec = 0.0f;
    kickbackCharges_ = std::max(0, kickbackCharges_ - 1);
    kickbackCooldown_ = 0.35f; kickbackFlashTimer_ = 0.35f;
    lightShow_.triggerFlash(LedColor::Cyan, 0.25f);
    bus.push({EventType::SlingshotHit, table_->kickbackCenterPx.x, table_->kickbackCenterPx.y, 1.2f, kickbackCharges_, 2});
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
            const float bxPx = cfg::mToPx(bPos.x), byPx = cfg::mToPx(bPos.y);
            float dx = bxPx - b.posPx.x, dy = byPx - b.posPx.y;
            float len = std::hypot(dx, dy);
            if (len < 0.001f) { dx = 0.0f; dy = -1.0f; len = 1.0f; }
            if (dy / len > 0.85f && std::fabs(dx / len) < 0.25f) {
                dx += ((dx >= 0.0f) ? 0.36f : -0.36f) * len;
                len = std::hypot(dx, dy);
            }

            bs.rapidBumperHits = static_cast<uint8_t>(std::min<int>(20, bs.rapidBumperHits + 1));
            bs.rapidBumperTimer = 1.6f;

            const bool frenzy = (comboCount_ >= 4);
            const float mScale = 0.90f * massScaleForBall(bs, 0.65f, 2.8f) + 0.10f;
            const float imp = tuning_.bumperImpulseNs * (frenzy ? 0.80f : 1.0f) * mScale;
            float ix = dx / len + rng.rangeFloat(-0.10f, 0.10f);
            float iy = dy / len + rng.rangeFloat(-0.10f, 0.10f);

            if (std::fabs(iy) < 0.24f) iy += 0.26f;
            if (frenzy) {
                ix += (dx >= 0.0f) ? 0.12f : -0.12f;
                iy += 0.14f;
            }
            deflectAwayFromCenterDrain(bxPx, byPx, table_->leftFlipper.pivotPx.y, ix, iy);
            if (bs.rapidBumperHits >= 6) {
                const float side = (bxPx < table_->centerlineX) ? -1.0f : 1.0f;
                bs.body->SetLinearVelocity(b2Vec2(side * 3.4f, 7.6f));
                bs.rapidBumperHits = 0;
            } else {
                bs.body->ApplyLinearImpulseToCenter(b2Vec2(ix * imp, iy * imp), true);
            }
            bumperCooldowns_[hit.targetIndex] = 0.075f;
            bumperSnaps_[hit.targetIndex].flashTimer = 0.18f;
            bumperSnaps_[hit.targetIndex].recoil01 = 1.0f;
            ++comboCount_;
            comboDecayTimer_ = 3.2f;
            lightShow_.triggerFlash(b.isAmber ? LedColor::Amber : LedColor::Cyan, 0.14f);
            const uint8_t tag = b.isAmber ? 1 : 0;
            bus.push({EventType::BumperHit, b.posPx.x, b.posPx.y, 1.0f, comboCount_, tag});
            bus.push({EventType::ComboStep, b.posPx.x, b.posPx.y, 1.0f, comboCount_, 0});
            if (comboCount_ >= 5 && inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
        } else if (hit.kind == HitKind::Slingshot && hit.targetIndex >= 0 && hit.targetIndex < table_->slingshotCount) {
            if (tilted_ || slingCooldowns_[hit.targetIndex] > 0.0f) continue;
            const auto& s = table_->slingshots[hit.targetIndex];
            b2Vec2 vel = bs.body->GetLinearVelocity();
            if (vel.y > 0.0f) vel.y *= 0.25f;
            vel.x *= 0.5f;
            bs.body->SetLinearVelocity(vel);
            float sx = s.kickerNormal.x, sy = s.kickerNormal.y;
            const b2Vec2 sPos = bs.body->GetPosition();
            deflectAwayFromCenterDrain(cfg::mToPx(sPos.x), cfg::mToPx(sPos.y), table_->leftFlipper.pivotPx.y, sx, sy);
            const float mScale = 0.90f * massScaleForBall(bs, 0.65f, 2.8f) + 0.10f;
            bs.body->ApplyLinearImpulseToCenter(
                b2Vec2(sx * tuning_.slingshotImpulseNs * mScale,
                       sy * tuning_.slingshotImpulseNs * mScale), true);
            slingCooldowns_[hit.targetIndex] = 0.08f;
            slingshotSnaps_[hit.targetIndex].flashTimer = 0.16f;
            bus.push({EventType::SlingshotHit, 0.5f * (s.kickerA.x + s.kickerB.x),
                      0.5f * (s.kickerA.y + s.kickerB.y), 1.0f, hit.targetIndex, static_cast<uint8_t>(s.isRight ? 1 : 0)});
        } else if (hit.kind == HitKind::Spinner) {
            if (spinnerCooldown_ > 0.0f) continue;
            spinnerVelRadPerSec_ = std::min(48.0f, spinnerVelRadPerSec_ + std::max(8.0f, bs.body->GetLinearVelocity().Length() * 2.2f));
            spinnerCooldown_ = 0.08f;
            bus.push({EventType::SpinnerTick, table_->spinner.centerPx.x, table_->spinner.centerPx.y, 0.9f, 1, 0});
        } else if (hit.kind == HitKind::RampEntry && hit.targetIndex >= 0 && hit.targetIndex < table_->rampCount) {
            const auto& ramp = table_->ramps[hit.targetIndex];
            if (!ramp.enabled || !bs.inPlayfield || bs.railCooldown > 0.0f) continue;
            const b2Vec2 vel = bs.body->GetLinearVelocity();
            if (vel.y > ramp.minEntryVyMps) continue;
            const float railLen = data::wireformRampLengthPx(ramp);
            const float speedPx = std::max(250.0f, std::min(390.0f, cfg::mToPx(vel.Length()) * 0.78f));
            bs.onRail = true; bs.activeRampIdx = hit.targetIndex; bs.railProgress = 0.0f;
            bs.railSpeedU = speedPx / railLen; bs.railTickStep = 0; bs.stuckSec = 0.0f;
            bs.body->SetLinearVelocity(b2Vec2_zero); bs.body->SetAngularVelocity(0.0f);
            bs.body->SetTransform(b2Vec2(cfg::pxToM(ramp.pts[0].x), cfg::pxToM(ramp.pts[0].y)), 0.0f);
            bs.body->SetEnabled(false);
            bus.push({EventType::UiClick, ramp.entryCenterPx.x, ramp.entryCenterPx.y, 1.0f, hit.targetIndex, 3});
        } else if (hit.kind == HitKind::GearHazard && hit.targetIndex >= 0 && hit.targetIndex < table_->gearCount) {
            if (tilted_ || gearCooldowns_[hit.targetIndex] > 0.0f) continue;
            const auto& gr = table_->gears[hit.targetIndex];
            const b2Vec2 pos = bs.body->GetPosition();
            const float dx = cfg::mToPx(pos.x) - gr.centerPx.x, dy = cfg::mToPx(pos.y) - gr.centerPx.y;
            const float len = std::max(0.001f, std::hypot(dx, dy));
            const float nx = dx / len, ny = dy / len, spinDir = (gr.angularVelRadPerSec >= 0.0f) ? 1.0f : -1.0f;
            const float tangImp = std::min(gr.tangentImpulseNs, 2.2f);
            float gx = nx * gr.radialImpulseNs - ny * spinDir * tangImp;
            float gy = ny * gr.radialImpulseNs + nx * spinDir * tangImp;
            deflectAwayFromCenterDrain(cfg::mToPx(pos.x), cfg::mToPx(pos.y), table_->leftFlipper.pivotPx.y, gx, gy);
            const float mScale = 0.90f * massScaleForBall(bs, 0.65f, 2.8f) + 0.10f;
            bs.body->SetAwake(true);
            bs.body->ApplyLinearImpulseToCenter(b2Vec2(gx * mScale, gy * mScale), true);
            clampBallVelocity(hit.ballIndex, tuning_.ballMaxSpeedMps);
            gearCooldowns_[hit.targetIndex] = 0.12f; gearSnaps_[hit.targetIndex].flashTimer = 0.18f;
            lightShow_.triggerFlash(LedColor::Amber, 0.14f);
            bus.push({EventType::SlingshotHit, gr.centerPx.x, gr.centerPx.y, 1.05f, hit.targetIndex, 3});
        } else if (hit.kind == HitKind::MovingObstacle && hit.targetIndex >= 0 && hit.targetIndex < table_->movingObstacleCount) {
            if (tilted_ || movingObstacleCooldowns_[hit.targetIndex] > 0.0f || !movingObstacleBodies_[hit.targetIndex]) continue;
            const auto& mo = table_->movingObstacles[hit.targetIndex];
            const b2Vec2 bPos = bs.body->GetPosition();
            const b2Vec2 mPos = movingObstacleBodies_[hit.targetIndex]->GetPosition();
            const float bxPx = cfg::mToPx(bPos.x), byPx = cfg::mToPx(bPos.y);
            const float mxPx = cfg::mToPx(mPos.x), myPx = cfg::mToPx(mPos.y);
            float dx = bxPx - mxPx, dy = byPx - myPx;
            float len = std::hypot(dx, dy);
            if (len < 0.001f) { dx = 0.0f; dy = -1.0f; len = 1.0f; }
            float ix = dx / len, iy = dy / len;
            if (std::fabs(iy) < 0.24f) iy += 0.26f;
            deflectAwayFromCenterDrain(bxPx, byPx, table_->leftFlipper.pivotPx.y, ix, iy);
            const float nlen = std::max(0.001f, std::hypot(ix, iy));
            ix /= nlen; iy /= nlen;
            const float mScale = 0.90f * massScaleForBall(bs, 0.65f, 2.8f) + 0.10f;
            bs.body->SetAwake(true);
            bs.body->ApplyLinearImpulseToCenter(b2Vec2(ix * mo.impulseNs * mScale, iy * mo.impulseNs * mScale), true);
            clampBallVelocity(hit.ballIndex, tuning_.ballMaxSpeedMps);
            movingObstacleCooldowns_[hit.targetIndex] = 0.09f;
            movingObstacleSnaps_[hit.targetIndex].flashTimer = 0.20f;
            movingObstacleSnaps_[hit.targetIndex].recoil01 = 1.0f;
            ++comboCount_;
            comboDecayTimer_ = 3.2f;
            lightShow_.triggerFlash(mo.isAmber ? LedColor::Amber : LedColor::Cyan, 0.16f);
            bus.push({EventType::BumperHit, mxPx, myPx, 1.05f, comboCount_, static_cast<uint8_t>(mo.isAmber ? 2 : 1)});
            if (comboCount_ >= 5 && inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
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
                comboDecayTimer_ = 4.5f;
                switch (table_->rolloverReward) {
                    case data::RolloverRewardKind::CoinJackpot:
                        comboCount_ += 2;
                        lightShow_.triggerFlash(LedColor::Amber, 0.32f);
                        bus.push({EventType::ComboStep, table_->centerlineX, 66.0f, 1.15f, comboCount_, 3});
                        if (inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
                        break;
                    case data::RolloverRewardKind::EmpowerSurge:
                        comboCount_ += 2;
                        lightShow_.triggerFlash(LedColor::Violet, 0.32f);
                        bus.push({EventType::ComboStep, table_->centerlineX, 66.0f, 1.15f, comboCount_, 4});
                        if (inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
                        break;
                    case data::RolloverRewardKind::MultiballFastLock:
                        comboCount_ += 3;
                        lightShow_.triggerFlash(LedColor::Violet, 0.36f);
                        bus.push({EventType::ComboStep, table_->centerlineX, 66.0f, 1.2f, comboCount_, 2});
                        unlockAlcove(1, bus);
                        addKickbackCharge(1);
                        break;
                    case data::RolloverRewardKind::DefensePostKick:
                    default:
                        comboCount_ += 2;
                        lightShow_.triggerFlash(LedColor::Cyan, 0.30f);
                        bus.push({EventType::ComboStep, table_->centerlineX, 66.0f, 1.1f, comboCount_, 2});
                        if (inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
                        raiseCenterPost(12.0f, bus);
                        addKickbackCharge(1);
                        break;
                }
            }
        } else if (hit.kind == HitKind::DropTarget && hit.targetIndex >= 0 && hit.targetIndex < table_->dropTargetCount) {
            if (tilted_ || dropTargetDown_[hit.targetIndex]) continue;
            dropTargetDown_[hit.targetIndex] = true; setDropTargetActive(hit.targetIndex, false);
            const auto& dt = table_->dropTargets[hit.targetIndex];
            const float mScale = massScaleForBall(bs, 0.65f, 2.8f);
            bs.body->ApplyLinearImpulseToCenter(b2Vec2(dt.normal.x * 1.6f * mScale, dt.normal.y * 1.6f * mScale), true);
            ++comboCount_; comboDecayTimer_ = 3.5f;
            if (comboCount_ >= 5 && inPlayfieldBallCount() <= 1) unlockAlcove(1, bus);
            const int downCount = dropTargetsDownCount();
            bus.push({EventType::BarrierHit, dt.centerPx.x, dt.centerPx.y, 1.0f, downCount, 1});
            bus.push({EventType::UiClick, dt.centerPx.x, dt.centerPx.y, 0.9f, hit.targetIndex, 1});
            if (downCount == table_->dropTargetCount) {
                dropResetTimer_ = 1.5f; lightShow_.triggerFlash(LedColor::Amber, 0.35f);
                bus.push({EventType::ComboStep, dt.centerPx.x + 12.0f, dt.centerPx.y, 1.1f, comboCount_, 1});
                unlockAlcove(0, bus); raiseCenterPost(12.0f, bus); addKickbackCharge(1);
            }
        } else if (hit.kind == HitKind::Hole && hit.targetIndex >= 0 && hit.targetIndex < table_->holeCount) {
            if (!alcoveUnlocked_[hit.targetIndex] || bs.holeCooldown > 0.0f) continue;
            const auto& hole = table_->holes[hit.targetIndex];
            bs.captured = true; bs.capturedHoleIdx = hit.targetIndex; bs.captureTimer = 0.45f; bs.stuckSec = 0.0f;
            bs.body->SetLinearVelocity(b2Vec2_zero); bs.body->SetAngularVelocity(0.0f);
            bs.body->SetTransform(b2Vec2(cfg::pxToM(hole.posPx.x), cfg::pxToM(hole.posPx.y)), 0.0f);
            bs.body->SetEnabled(false);
            bus.push({EventType::HoleCaptured, hole.posPx.x, hole.posPx.y, 1.0f, hit.targetIndex, static_cast<uint8_t>(hole.kind)});
        } else if (hit.kind == HitKind::Kickback) {
            if (tilted_ || kickbackCharges_ <= 0 || kickbackCooldown_ > 0.0f || !bs.inPlayfield) continue;
            const float xPx = cfg::mToPx(bs.body->GetPosition().x);
            const float kbRight = table_->kickbackCenterPx.x + table_->kickbackHalfW - 0.5f;
            if (xPx <= table_->leftWallXPx || xPx >= kbRight) continue;
            if (bs.body->GetLinearVelocity().y < -1.0f) continue;
            fireKickback(bs, bus);
        } else if (hit.kind == HitKind::Flipper) {
            if (tilted_ || !bs.inPlayfield || flipperHitCooldown_[hit.ballIndex] > 0.0f) continue;
            flipperHitCooldown_[hit.ballIndex] = 0.16f;
            const b2Vec2 bPos = bs.body->GetPosition();
            bus.push({EventType::FlipperHit, cfg::mToPx(bPos.x), cfg::mToPx(bPos.y), 1.0f,
                      hit.ballIndex, static_cast<uint8_t>(hit.targetIndex & 0xFF)});
        }
    }
    pendingHitCount_ = 0;
}
}
