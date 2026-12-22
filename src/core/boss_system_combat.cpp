#include "core/boss_system.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

constexpr float kBossHitCooldownSec = 0.30f;

float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

bool circleVsAabb(float cx, float cy, float cr, float bx, float by, float hw, float hh,
                  float& outNx, float& outNy) {
    const float closestX = clampf(cx, bx - hw, bx + hw);
    const float closestY = clampf(cy, by - hh, by + hh);
    const float dx = cx - closestX;
    const float dy = cy - closestY;
    const float d2 = dx * dx + dy * dy;
    if (d2 > cr * cr) return false;
    if (d2 > 0.0001f) {
        const float d = std::sqrt(d2);
        outNx = dx / d;
        outNy = dy / d;
    } else {
        outNx = 0.0f;
        outNy = (cy >= by) ? 1.0f : -1.0f;
    }
    return true;
}

}

void BossSystem::spawnBarrier(float xPx, float yPx, int hp) {
    for (int i = 0; i < cfg::kMaxBarriers; ++i) {
        if (barriers_[i].active) continue;
        barriers_[i] = {true, xPx, yPx, 24.0f, 6.0f, hp, hp, 0.0f, 0.0f, 0.0f};
        return;
    }
}

void BossSystem::spawnMinion(float xPx, float yPx, float vxPx, float vyPx) {
    int count = 0;
    for (int i = 0; i < cfg::kMaxMinions; ++i) if (minions_[i].active) ++count;
    if (count >= (hardMode_ ? 5 : 4)) return;
    for (int i = 0; i < cfg::kMaxMinions; ++i) {
        if (minions_[i].active) continue;
        minions_[i] = {true, xPx, yPx, vxPx, vyPx, 9.0f, 0.0f, 0.0f};
        return;
    }
}

void BossSystem::executeAttack(data::BossAttackKind kind, const BossDamageModifiers& mods, EventBus& bus, Rng& rng) {
    const int barrierHp = (isMultiWave() && bossWave_ == 1) ? (mods.oneHitBarriers ? 2 : 3)
                                                            : (mods.oneHitBarriers ? 1 : (hardMode_ ? 3 : 2));
    switch (kind) {
        case data::BossAttackKind::ChargedBarrier: {
            int activeCount = 0;
            for (int i = 0; i < cfg::kMaxBarriers; ++i) if (barriers_[i].active) ++activeCount;
            if (activeCount == 0) {
                spawnBarrier(80.0f, 190.0f, barrierHp);
                spawnBarrier(158.0f, 190.0f, barrierHp);
            } else if (activeCount < cfg::kMaxBarriers) {
                spawnBarrier(119.0f, 194.0f, barrierHp);
            }
            if (hardMode_) {
                spawnHazardOrb(xPx_ - 20.0f, yPx_ + 18.0f, -18.0f, 50.0f);
                spawnHazardOrb(xPx_ + 20.0f, yPx_ + 18.0f,  18.0f, 50.0f);
            }
            bus.push({EventType::BarrierHit, xPx_, yPx_, 0.9f, activeCount, 10});
            break;
        }
        case data::BossAttackKind::MinionWave: {
            const float dir = rng.chance(0.5f) ? 1.0f : -1.0f;
            const float spd = hardMode_ ? 54.0f : 44.0f;
            spawnMinion(72.0f, 180.0f, spd * dir, 24.0f);
            spawnMinion(166.0f, 180.0f, -spd * dir, -24.0f);
            if (hardMode_) spawnMinion(119.0f, 168.0f, 28.0f * dir, 36.0f);
            bus.push({EventType::UiClick, xPx_, yPx_, 0.9f, hardMode_ ? 3 : 2, 10});
            break;
        }
        case data::BossAttackKind::FlipperJamPulse:
            flipperJamTimer_ = hardMode_ ? 2.25f : 2.0f;
            if (hardMode_) {
                spawnHazardOrb(xPx_ - 14.0f, yPx_ + 20.0f, -16.0f, 56.0f);
                spawnHazardOrb(xPx_ + 14.0f, yPx_ + 20.0f,  16.0f, 56.0f);
            }
            bus.push({EventType::NudgeWarn, xPx_, yPx_, 0.9f, 0, 10});
            break;
        case data::BossAttackKind::IronGateSweep:
            ironGateTimer_ = hardMode_ ? 3.8f : 3.2f;
            ironGatePhase_ = 0.0f;
            ironGateXPx_ = 119.0f;
            if (hardMode_) spawnMinion(119.0f, 172.0f, rng.chance(0.5f) ? 50.0f : -50.0f, 20.0f);
            bus.push({EventType::BarrierHit, 119.0f, kIronGateYPx, 1.0f, 0, 10});
            break;
        case data::BossAttackKind::SiphonDrain:
            siphonTimer_ = hardMode_ ? 4.2f : 3.6f;
            siphonTickAccum_ = 0.0f;
            if (hardMode_) {
                spawnHazardOrb(xPx_ - 22.0f, yPx_ + 18.0f, -24.0f, 44.0f);
                spawnHazardOrb(xPx_ + 22.0f, yPx_ + 18.0f,  24.0f, 44.0f);
            }
            bus.push({EventType::NudgeWarn, xPx_, yPx_, 1.0f, 0, 12});
            break;
        case data::BossAttackKind::MortarBarrage:
            spawnHazardOrb(xPx_ - 16.0f, yPx_ + 18.0f, -22.0f, 52.0f);
            spawnHazardOrb(xPx_,         yPx_ + 22.0f,   0.0f, 56.0f);
            spawnHazardOrb(xPx_ + 16.0f, yPx_ + 18.0f,  22.0f, 52.0f);
            if (hardMode_) {
                spawnHazardOrb(xPx_ - 28.0f, yPx_ + 14.0f, -36.0f, 48.0f);
                spawnHazardOrb(xPx_ + 28.0f, yPx_ + 14.0f,  36.0f, 48.0f);
            }
            bus.push({EventType::BarrierHit, xPx_, yPx_ + 18.0f, 1.0f, hardMode_ ? 5 : 3, 11});
            break;
        case data::BossAttackKind::ShieldPlates:
            shieldPlatesMask_ = 0x7u;
            if (hardMode_) spawnMinion(xPx_, yPx_ + 26.0f, rng.chance(0.5f) ? 48.0f : -48.0f, 24.0f);
            bus.push({EventType::BarrierHit, xPx_, yPx_, 1.0f, 3, 10});
            break;
    }
}

void BossSystem::updateMovement(float dtSec, EventBus& bus) {
    if (stunTimer_ > 0.0f || !def_) return;
    const float baseMult = isMultiWave() ? ((bossWave_ == 1) ? 1.15f : ((bossWave_ == 3) ? 1.45f : 1.10f)) : 1.0f;
    const float spdMult = baseMult * (hardMode_ ? 1.22f : 1.0f);
    moveTime_ += dtSec * def_->moveSpeed * spdMult;
    float tx = def_->homeXPx;
    float ty = def_->homeYPx;
    const data::BossMovePattern pat = isMultiWave()
        ? ((bossWave_ == 1) ? data::BossMovePattern::PendulumSweep
          : ((bossWave_ == 2) ? data::BossMovePattern::WarpBlink : data::BossMovePattern::FigureEight))
        : def_->pattern;
    switch (pat) {
        case data::BossMovePattern::PendulumSweep:
            tx += std::sin(moveTime_) * def_->moveAmpXPx;
            ty += std::cos(moveTime_ * 2.0f) * (def_->moveAmpYPx * 0.55f);
            break;
        case data::BossMovePattern::FigureEight:
            tx += std::sin(moveTime_) * def_->moveAmpXPx;
            ty += std::sin(moveTime_ * 2.0f) * def_->moveAmpYPx;
            break;
        case data::BossMovePattern::WardenPatrol:
            tx += std::sin(moveTime_ * 0.85f) * def_->moveAmpXPx;
            ty += std::sin(moveTime_ * 1.45f) * def_->moveAmpYPx;
            break;
        case data::BossMovePattern::WarpBlink: {
            warpBlinkTimer_ += dtSec;
            const float blinkPeriod = hardMode_ ? (isMultiWave() ? 2.1f : 2.7f) : (isMultiWave() ? 2.6f : 3.4f);
            if (warpBlinkTimer_ >= blinkPeriod) {
                warpBlinkTimer_ = 0.0f;
                bus.push({EventType::PortalEntered, xPx_, yPx_, 0.9f, 0, 3});
                warpOnRight_ = !warpOnRight_;
                xPx_ = warpOnRight_ ? 174.0f : 64.0f;
                yPx_ = 118.0f;
                bus.push({EventType::PortalEntered, xPx_, yPx_, 1.1f, 1, 3});
                return;
            }
            const float anchorX = warpOnRight_ ? 174.0f : 64.0f;
            tx = anchorX + std::sin(moveTime_ * 1.8f) * 14.0f;
            ty = 118.0f + std::cos(moveTime_ * 2.2f) * 10.0f;
            break;
        }
        case data::BossMovePattern::OrbitSplit: {
            const float ox = std::cos(moveTime_) * def_->moveAmpXPx;
            const float oy = std::sin(moveTime_ * 2.0f) * (def_->moveAmpYPx * 0.65f);
            tx = def_->homeXPx + ox;
            ty = def_->homeYPx + oy;
            mirrorTwinXPx_ = clampf(def_->homeXPx - ox, 48.0f, 190.0f);
            mirrorTwinYPx_ = clampf(def_->homeYPx - oy, 92.0f, 176.0f);
            break;
        }
        case data::BossMovePattern::StationaryTurret:
            tx += std::sin(moveTime_ * 0.55f) * (def_->moveAmpXPx * 0.55f);
            ty += std::cos(moveTime_) * 4.0f;
            break;
    }
    xPx_ = clampf(tx, 48.0f, 190.0f);
    yPx_ = clampf(ty, 92.0f, 176.0f);
}

bool BossSystem::handleHpDepleted(EventBus& bus) {
    if (bossWave_ < bossMaxWaves_) {
        ++bossWave_;
        hp_ = maxHp_;
        telegraphTimer_ = 0.0f;
        flipperJamTimer_ = 0.0f;
        ironGateTimer_ = 0.0f;
        stunTimer_ = 0.0f;
        waveTransitionTimer_ = 1.8f;
        attackCooldown_ = 1.8f;
        for (int i = 0; i < cfg::kMaxBarriers; ++i) barriers_[i].active = false;
        for (int i = 0; i < cfg::kMaxMinions; ++i) minions_[i].active = false;
        if (bossWave_ == 3) pendingWave3Meltdown_ = true;
        bus.push({EventType::BarrierShattered, xPx_, yPx_, 1.6f, bossWave_, 12});
        return false;
    }
    bus.push({EventType::BossDefeated, xPx_, yPx_, 1.5f, maxHp_,
              static_cast<uint8_t>(def_ ? data::bossDeathProfile(def_->id) : 0u)});
    openVictoryPortal();
    return true;
}

void BossSystem::resolveBarriers(PinballWorld& world, const BossDamageModifiers& mods,
                                 EventBus& bus, BossStepResult& out) {
    if (!active_ || encounterOnly_ || defeated_) return;
    for (int b = 0; b < cfg::kMaxBarriers; ++b) {
        BossBarrier& bar = barriers_[b];
        if (!bar.active) continue;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const BallSnapshot& ball = world.ball(i);
            if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
            if (bar.hitCooldown > 0.0f) continue;
            float nx = 0.0f, ny = 0.0f;
            if (!circleVsAabb(ball.xPx, ball.yPx, ball.radiusPx + 1.0f,
                              bar.xPx, bar.yPx, bar.halfWPx, bar.halfHPx, nx, ny)) {
                continue;
            }
            if (mods.phaseNextBarrier && !out.phasedBarrierNow) {
                bar.hp = 0;
                out.phasedBarrierNow = true;
            } else {
                world.applyBallImpulse(i, nx * 2.8f, ny * 2.8f);
                bar.hp -= 1;
            }
            bar.hitCooldown = 0.14f;
            bar.flashTimer = 0.16f;
            if (bar.hp <= 0) {
                bar.active = false;
                stunTimer_ = std::max(stunTimer_, 2.0f + mods.barrierStunBonusSec);
                telegraphTimer_ = 0.0f;
                out.barriersBroken += 1;
                out.coinsEarned += mods.barrierBonusCoins;
                out.xpEarned += 20;
                bus.push({EventType::BarrierShattered, bar.xPx, bar.yPx, 1.1f, b, 10});
            } else {
                bus.push({EventType::BarrierHit, bar.xPx, bar.yPx, 0.9f, bar.hp, 10});
            }
            break;
        }
    }
}

void BossSystem::resolveMinions(float dtSec, PinballWorld& world, const BossDamageModifiers& mods,
                                EventBus& bus, BossStepResult& out) {
    for (int m = 0; m < cfg::kMaxMinions; ++m) {
        BossMinion& mn = minions_[m];
        if (!mn.active) continue;
        mn.hitCooldown = std::max(0.0f, mn.hitCooldown - dtSec);
        mn.spinRad += dtSec * 5.5f;
        mn.xPx += mn.vxPx * dtSec;
        mn.yPx += mn.vyPx * dtSec;
        if (mn.xPx < 40.0f) { mn.xPx = 40.0f; mn.vxPx = std::fabs(mn.vxPx); }
        if (mn.xPx > 198.0f) { mn.xPx = 198.0f; mn.vxPx = -std::fabs(mn.vxPx); }
        if (mn.yPx < 106.0f) { mn.yPx = 106.0f; mn.vyPx = std::fabs(mn.vyPx); }
        const float maxMinionY = std::min(278.0f, world.table().funnelTopYPx - 76.0f);
        if (mn.yPx > maxMinionY) { mn.yPx = maxMinionY; mn.vyPx = -std::fabs(mn.vyPx); }

        if (mn.hitCooldown > 0.0f) continue;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const BallSnapshot& ball = world.ball(i);
            if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
            const float dx = ball.xPx - mn.xPx;
            const float dy = ball.yPx - mn.yPx;
            const float hitR = ball.radiusPx + mn.radiusPx;
            if (dx * dx + dy * dy <= hitR * hitR) {
                if (!mods.piercesMinions) {
                    const float len = std::max(1.0f, std::hypot(dx, dy));
                    world.applyBallImpulse(i, (dx / len) * 2.1f, (dy / len) * 2.1f);
                }
                mn.active = false;
                out.minionsKilled += 1;
                out.xpEarned += 6;
                out.coinsEarned += 1;
                out.cardShardsEarned += 1;
                bus.push({EventType::MinionKilled, mn.xPx, mn.yPx, 1.0f, 1, 0});
                break;
            }
        }
    }
}

bool BossSystem::checkSingleBossHull(float hx, float hy, int ballIdx, const BallSnapshot& ball,
                                     PinballWorld& world, const BossDamageModifiers& mods,
                                     EventBus& bus, Rng& rng, BossStepResult& out, bool isMirrorTwin) {
    const float bossR = radiusPx();
    const float dx = ball.xPx - hx;
    const float dy = ball.yPx - hy;
    if (isSpawning()) {
        const float graceR = ball.radiusPx + bossR + 4.0f;
        const float d2 = dx * dx + dy * dy;
        if (d2 <= graceR * graceR) {
            const float dist = std::max(1.0f, std::sqrt(d2));
            world.applyBallImpulse(ballIdx, (dx / dist) * 3.4f, (dy / dist) * 3.4f);
            ballHitCooldowns_[ballIdx] = 0.20f;
            bus.push({EventType::BarrierHit, hx, hy, 0.65f, 0, 10});
        }
        return false;
    }

    const float hitR = ball.radiusPx + bossR;
    const float d2 = dx * dx + dy * dy;
    if (d2 > hitR * hitR) return false;

    const float dist = std::max(1.0f, std::sqrt(d2));
    world.applyBallImpulse(ballIdx, (dx / dist) * 3.4f, (dy / dist) * 3.4f);
    ballHitCooldowns_[ballIdx] = kBossHitCooldownSec;

    const float spdPx = std::hypot(ball.vxPx, ball.vyPx);
    const float velFactor = clampf(0.85f + spdPx / 520.0f, 0.85f, 1.50f);
    const float ballKindMult = (ball.type == BallType::Mini) ? 0.65f
                             : ((ball.type == BallType::Iron) ? 1.15f : 1.0f);
    const float plateMult = (shieldPlatesMask_ != 0u) ? 0.55f : 1.0f;
    const bool glassCrit = mods.glassCritEnabled && (spdPx >= 300.0f);
    const bool shieldCrit = (shieldCritWindowTimer_ > 0.0f);
    const bool statCrit = !glassCrit && !shieldCrit && (mods.critChance01 > 0.001f) && rng.chance(mods.critChance01);
    const bool isCrit = glassCrit || shieldCrit || statCrit;
    const float critMult = glassCrit ? 3.0f : (shieldCrit ? 1.75f : (statCrit ? mods.critMult : 1.0f));

    const float rawDmg = mods.baseBallDamage * mods.tableMult * mods.comboMult *
                         mods.starterBallMult * mods.relicAndSynergyMult *
                         velFactor * ballKindMult * plateMult * critMult;
    const int hitCap = std::max(28, std::min(350, static_cast<int>(std::lround(static_cast<float>(maxHp_) * 0.28f))));
    const int dmg = std::min(hitCap, std::max(6, static_cast<int>(std::lround(rawDmg))));
    const int applied = std::min(hp_, dmg);
    hp_ -= applied;
    hitFlashTimer_ = 0.14f;
    out.bossDamageDealt += applied;
    out.maxSingleHit = std::max(out.maxSingleHit, applied);
    out.xpEarned += std::max(4, applied / 4);
    if (isMirrorTwin || hasMirrorTwin()) out.extraCharge01 += 0.08f;

    const float inten = clampf(0.75f + static_cast<float>(dmg) / 85.0f, 0.8f, 2.2f);
    const uint8_t tag = static_cast<uint8_t>((static_cast<uint8_t>(ball.type) & 0x3u) |
                                             (isCrit ? 0x4u : 0x0u) |
                                             (mods.powerupTagMask & 0x8u));
    bus.push({EventType::BossDamaged, hx, hy, inten, dmg, tag});

    if (hp_ <= 0) {
        if (handleHpDepleted(bus)) out.bossDefeatedNow = true;
        else out.waveClearedNow = true;
        return true;
    }
    return false;
}

void BossSystem::resolveBossHull(PinballWorld& world, const BossDamageModifiers& mods,
                                 EventBus& bus, Rng& rng, BossStepResult& out) {
    if (defeated_ || encounterOnly_) return;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& ball = world.ball(i);
        if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
        if (ballHitCooldowns_[i] > 0.0f) continue;
        if (checkSingleBossHull(xPx_, yPx_, i, ball, world, mods, bus, rng, out, false)) break;
        if (hasMirrorTwin() && ballHitCooldowns_[i] <= 0.0f) {
            if (checkSingleBossHull(mirrorTwinXPx_, mirrorTwinYPx_, i, ball, world, mods, bus, rng, out, true)) break;
        }
    }
}

}
