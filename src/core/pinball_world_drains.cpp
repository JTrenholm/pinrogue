#include "core/pinball_world.h"

#include <algorithm>
#include <cmath>

namespace core {

void PinballWorld::updateHolesAndDrains(float dtSec, EventBus& bus, Rng& rng) {
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        BallSlot& bs = balls_[i];
        if (!bs.active || !bs.body) continue;
        bs.holeCooldown = std::max(0.0f, bs.holeCooldown - dtSec);
        bs.railCooldown = std::max(0.0f, bs.railCooldown - dtSec);
        bs.warpCooldown = std::max(0.0f, bs.warpCooldown - dtSec);
        if (bs.rapidBumperTimer > 0.0f) {
            bs.rapidBumperTimer = std::max(0.0f, bs.rapidBumperTimer - dtSec);
            if (bs.rapidBumperTimer == 0.0f) bs.rapidBumperHits = 0;
        }

        if (bs.rescuing) {
            bs.rescueTimer -= dtSec;
            const float rawT = std::max(0.0f, std::min(1.0f, 1.0f - (bs.rescueTimer / kRescueDurationSec)));
            const float easeT = rawT * rawT * (3.0f - 2.0f * rawT);
            const data::CubicBezier arc{
                bs.rescueStartPx, {bs.rescueStartPx.x + 28.0f, table_->drainYPx - 90.0f},
                {table_->plungerSpawnPx.x, table_->plungerSpawnPx.y - 80.0f}, table_->plungerSpawnPx, 1
            };
            const data::Vec2 p = data::evalCubicBezier(arc, easeT);
            bs.body->SetTransform(b2Vec2(cfg::pxToM(p.x), cfg::pxToM(p.y)), 0.0f);
            if (bs.rescueTimer <= 0.0f) {
                bs.rescuing = false;
                bs.inPlayfield = false;
                bs.holeCooldown = 0.60f;
                bs.stuckSec = 0.0f;
                bs.trapSec = 0.0f;
                bs.body->SetTransform(b2Vec2(cfg::pxToM(table_->plungerSpawnPx.x),
                                             cfg::pxToM(table_->plungerSpawnPx.y)), 0.0f);
                bs.body->SetLinearVelocity(b2Vec2_zero);
                bs.body->SetAngularVelocity(0.0f);
                bs.body->SetEnabled(true);
                bs.body->SetAwake(true);
                bus.push({EventType::UiClick, table_->plungerSpawnPx.x, table_->plungerSpawnPx.y, 0.9f, i, 4});
            }
            continue;
        }

        if (bs.onRail) {
            const int rIdx = (bs.activeRampIdx >= 0 && bs.activeRampIdx < table_->rampCount) ? bs.activeRampIdx : 0;
            const auto& ramp = table_->ramps[rIdx];
            bs.railProgress += bs.railSpeedU * dtSec;
            const int stepIdx = static_cast<int>(bs.railProgress * 4.0f);
            const data::Vec2 p = data::evalWireformRamp(ramp, std::min(1.0f, bs.railProgress));
            bs.body->SetTransform(b2Vec2(cfg::pxToM(p.x), cfg::pxToM(p.y)), 0.0f);
            if (stepIdx > bs.railTickStep && stepIdx < 4) {
                bs.railTickStep = stepIdx;
                bus.push({EventType::SpinnerTick, p.x, p.y, 0.55f, 1, 1});
            }
            if (bs.railProgress >= 1.0f) {
                bs.onRail = false;
                bs.activeRampIdx = -1;
                bs.railProgress = 0.0f;
                bs.railCooldown = 0.85f;
                bs.stuckSec = 0.0f;
                bs.trapSec = 0.0f;
                bs.body->SetEnabled(true);
                bs.body->SetAwake(true);
                bs.body->SetLinearVelocity(b2Vec2(ramp.exitVxMps, ramp.exitVyMps));
                ++rampClearedCount_;
                if ((++rampKickbackCounter_ % 2) == 0) addKickbackCharge(1);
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
                if (holeIdx < 0 || holeIdx >= table_->holeCount) {
                    bs.captured = false;
                    bs.capturedHoleIdx = -1;
                    bs.body->SetEnabled(true);
                    continue;
                }
                const auto& hole = table_->holes[holeIdx];
                if (hole.kind == data::HoleKind::Multiball && inPlayfieldBallCount() <= 1) {
                    if (lockedBalls_ == 0) {
                        lockedBalls_ = 1;
                        const BallType lockedType = bs.type;
                        destroyBallSlot(i);
                        if (!hasBallInShooter()) spawnBallInShooter(lockedType);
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
                        bs.trapSec = 0.0f;
                        bs.body->SetEnabled(true);
                        bs.body->SetAwake(true);
                        const BallType mbType = bs.type;
                        bs.body->SetLinearVelocity(b2Vec2(hole.ejectVxMps, hole.ejectVyMps));
                        const float elen = std::max(0.1f, std::hypot(hole.ejectVxMps, hole.ejectVyMps));
                        const float sx0 = std::max(26.0f, std::min(212.0f, hole.posPx.x + (hole.ejectVxMps / elen) * 20.0f));
                        const float sy0 = std::max(44.0f, std::min(table_->funnelTopYPx - 46.0f, hole.posPx.y + (hole.ejectVyMps / elen) * 20.0f));
                        const float kx = table_->kickoutSpawnPx.x;
                        const float ky = table_->kickoutSpawnPx.y;
                        const float extraPos[4][4] = {
                            { sx0, sy0, -3.4f, 9.6f },
                            { kx, ky, 2.6f, 7.8f },
                            { std::max(30.0f, kx - 22.0f), ky + 14.0f, -4.6f, 6.2f },
                            { std::min(208.0f, kx + 22.0f), ky + 14.0f, 4.6f, 6.2f }
                        };
                        const int extraTotal = std::max(2, std::min(4, multiballExtraCount_));
                        for (int ex = 0; ex < extraTotal && activeBallCount() < cfg::kMaxBalls; ++ex) {
                            spawnPlayfieldBall(extraPos[ex][0], extraPos[ex][1],
                                               extraPos[ex][2], extraPos[ex][3], mbType, false);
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
                bs.trapSec = 0.0f;
                bs.body->SetEnabled(true);
                bs.body->SetAwake(true);
                if (hole.kind == data::HoleKind::Warp) {
                    const float wx = table_->centerlineX;
                    const float wy = std::max(60.0f, table_->funnelTopYPx - 94.0f);
                    const float ejVx = ((hole.posPx.x < table_->centerlineX) ? 2.6f : -2.6f) + rng.rangeFloat(-0.30f, 0.30f);
                    bs.body->SetTransform(b2Vec2(cfg::pxToM(wx), cfg::pxToM(wy)), 0.0f);
                    bs.body->SetLinearVelocity(b2Vec2(ejVx, -5.5f));
                    ballSnaps_[i].trailCount = 0;
                    lightShow_.triggerFlash(LedColor::Cyan, 0.32f);
                } else {
                    bs.body->SetLinearVelocity(b2Vec2(hole.ejectVxMps + rng.rangeFloat(-0.30f, 0.30f),
                                                      hole.ejectVyMps + rng.rangeFloat(-0.20f, 0.20f)));
                }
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
            bs.trapSec = 0.0f;
            bs.trapAnchorPx = {xPx, yPx};
            if (ballSaveArmed_ && tuning_.ballSaveSec > 0.0f) {
                ballSaveTimer_ = std::max(ballSaveTimer_, tuning_.ballSaveSec);
                ballSaveArmed_ = false;
            }
        }

        if (bs.inPlayfield && table_->hasWarpPair && bs.warpCooldown <= 0.0f) {
            const float dA = std::hypot(xPx - table_->warpA.x, yPx - table_->warpA.y);
            const float dB = std::hypot(xPx - table_->warpB.x, yPx - table_->warpB.y);
            const float wr = table_->warpRadiusPx;
            if (dA <= wr || dB <= wr) {
                const data::Vec2& src = (dA <= wr) ? table_->warpA : table_->warpB;
                const data::Vec2& dst = (dA <= wr) ? table_->warpB : table_->warpA;
                b2Vec2 vel = bs.body->GetLinearVelocity();
                float spd = vel.Length();
                if (spd < 7.5f) {
                    const float nx = (dst.x < table_->centerlineX) ? 0.45f : -0.45f;
                    vel.Set(nx * 8.0f, 6.8f);
                } else {
                    const float scale = std::min(tuning_.ballMaxSpeedMps, std::max(7.5f, spd)) / spd;
                    vel *= scale;
                }
                bs.body->SetTransform(b2Vec2(cfg::pxToM(dst.x), cfg::pxToM(dst.y)), 0.0f);
                bs.body->SetLinearVelocity(vel);
                bs.body->SetAwake(true);
                bs.warpCooldown = 1.0f;
                bs.stuckSec = 0.0f;
                bs.trapSec = 0.0f;
                ballSnaps_[i].trailCount = 0;
                warpFlashTimer_[0] = warpFlashTimer_[1] = 0.35f;
                lightShow_.triggerFlash(LedColor::Violet, 0.32f);
                bus.push({EventType::PortalEntered, src.x, src.y, 0.9f, i, 3});
                bus.push({EventType::PortalEntered, dst.x, dst.y, 1.1f, i, 3});
                continue;
            }
        }

        const float kbWallX = table_->kickbackCenterPx.x + table_->kickbackHalfW;
        if (bs.inPlayfield && kickbackCharges_ > 0 && !tilted_ && kickbackCooldown_ <= 0.0f) {
            const float vyMps = bs.body->GetLinearVelocity().y;
            const float kbTop = table_->kickbackCenterPx.y - table_->kickbackHalfH;
            const float kbCornerY = table_->funnelTopYPx - 21.8f;
            const float kbBot = table_->funnelTopYPx + 12.0f;
            const bool inUpperChute = (xPx > table_->leftWallXPx && xPx < kbWallX - 0.5f &&
                                       yPx >= kbTop && yPx <= kbCornerY);
            const float wallSlopeY = kbCornerY + (xPx - kbWallX) * (25.0f / std::max(1.0f, 69.0f - kbWallX));
            const bool inLowerChute = (xPx > table_->leftWallXPx && xPx < 42.0f &&
                                       yPx > kbCornerY && yPx <= kbBot && yPx > wallSlopeY + 5.0f);
            if ((inUpperChute || inLowerChute) && vyMps > -1.0f) {
                fireKickback(bs, bus);
            }
        }

        if (bs.inPlayfield) {
            const float spd = bs.body->GetLinearVelocity().Length();
            const bool inLeftChute = (xPx > table_->leftWallXPx - 1.0f && xPx < kbWallX + 2.0f &&
                                      yPx >= table_->funnelTopYPx - 76.0f && yPx < table_->drainYPx - 10.0f);
            if (spd < 0.45f && (yPx < table_->funnelTopYPx - 21.0f || inLeftChute)) {
                bs.stuckSec += dtSec;
                if (bs.stuckSec > 1.1f) {
                    bs.body->SetAwake(true);
                    if (inLeftChute) {
                        bs.body->SetTransform(b2Vec2(cfg::pxToM(table_->kickbackCenterPx.x), cfg::pxToM(yPx)), 0.0f);
                        bs.body->SetLinearVelocity(b2Vec2(0.0f, -12.5f));
                    } else {
                        const float side = (xPx < table_->centerlineX) ? 1.0f : -1.0f;
                        bs.body->SetLinearVelocity(b2Vec2(side * 4.2f, -4.5f));
                    }
                    bs.stuckSec = 0.0f;
                }
            } else {
                bs.stuckSec = 0.0f;
            }

            if ((yPx < table_->funnelTopYPx - 42.0f || inLeftChute) &&
                std::hypot(xPx - bs.trapAnchorPx.x, yPx - bs.trapAnchorPx.y) < 24.0f) {
                bs.trapSec += dtSec;
                if (bs.trapSec > 2.4f) {
                    const float rx = table_->centerlineX + rng.rangeFloat(-10.0f, 10.0f);
                    const float ry = table_->funnelTopYPx - 62.0f;
                    bs.body->SetTransform(b2Vec2(cfg::pxToM(rx), cfg::pxToM(ry)), 0.0f);
                    bs.body->SetLinearVelocity(b2Vec2(rng.rangeFloat(-1.6f, 1.6f), 2.8f));
                    bs.body->SetAngularVelocity(0.0f);
                    bs.body->SetAwake(true);
                    ballSnaps_[i].trailCount = 0;
                    bs.trapSec = 0.0f;
                    bs.stuckSec = 0.0f;
                    bs.trapAnchorPx = {rx, ry};
                    lightShow_.triggerFlash(LedColor::Cyan, 0.25f);
                    bus.push({EventType::PortalEntered, rx, ry, 0.85f, i, 3});
                }
            } else {
                bs.trapAnchorPx = {xPx, yPx};
                bs.trapSec = 0.0f;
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
                bs.trapSec = 0.0f;
                bs.body->SetLinearVelocity(b2Vec2_zero);
                bs.body->SetAngularVelocity(0.0f);
                bs.body->SetEnabled(false);
                lightShow_.triggerFlash(LedColor::Cyan, 0.35f);
                bus.push({EventType::BallSaved, xPx, table_->drainYPx - 16.0f, 1.0f, i, 0});
            } else if (canSave) {
                bs.body->SetTransform(b2Vec2(cfg::pxToM(table_->kickoutSpawnPx.x),
                                             cfg::pxToM(table_->kickoutSpawnPx.y)), 0.0f);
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

}
