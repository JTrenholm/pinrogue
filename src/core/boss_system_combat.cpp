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

} // namespace

void BossSystem::resolveBarriers(PinballWorld& world, const BossDamageModifiers& mods,
                                 EventBus& bus, BossStepResult& out) {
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
            world.applyBallImpulse(i, nx * 2.8f, ny * 2.8f);
            bar.hitCooldown = 0.14f;
            bar.flashTimer = 0.16f;
            bar.hp -= 1;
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

void BossSystem::resolveIronGate(PinballWorld& world, EventBus& bus) {
    if (ironGateTimer_ <= 0.0f || ironGateCooldown_ > 0.0f) return;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& ball = world.ball(i);
        if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
        float nx = 0.0f, ny = 0.0f;
        if (circleVsAabb(ball.xPx, ball.yPx, ball.radiusPx + 1.0f,
                         ironGateXPx_, kIronGateYPx, 22.0f, 5.0f, nx, ny)) {
            world.applyBallImpulse(i, nx * 2.6f, (ny >= 0.0f ? 1.0f : -1.0f) * 2.8f);
            ironGateCooldown_ = 0.14f;
            bus.push({EventType::BarrierHit, ironGateXPx_, kIronGateYPx, 0.85f, 1, 10});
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
        if (mn.yPx > 250.0f) { mn.yPx = 250.0f; mn.vyPx = -std::fabs(mn.vyPx); }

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
                out.xpEarned += 18;
                out.coinsEarned += 6;
                out.cardShardsEarned += 1;
                bus.push({EventType::MinionKilled, mn.xPx, mn.yPx, 1.0f, 1, 0});
                break;
            }
        }
    }
}

void BossSystem::resolveBossHull(PinballWorld& world, const BossDamageModifiers& mods,
                                 EventBus& bus, BossStepResult& out) {
    if (defeated_) return;
    const float bossR = radiusPx();
    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& ball = world.ball(i);
        if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
        if (ballHitCooldowns_[i] > 0.0f) continue;

        const float dx = ball.xPx - xPx_;
        const float dy = ball.yPx - yPx_;
        if (spawnGraceTimer_ > 0.0f) {
            const float graceR = ball.radiusPx + bossR + 4.0f;
            const float d2 = dx * dx + dy * dy;
            if (d2 <= graceR * graceR) {
                const float dist = std::max(1.0f, std::sqrt(d2));
                world.applyBallImpulse(i, (dx / dist) * 3.4f, (dy / dist) * 3.4f);
                ballHitCooldowns_[i] = 0.20f;
                bus.push({EventType::BarrierHit, xPx_, yPx_, 0.65f, 0, 10});
            }
            continue;
        }

        const float hitR = ball.radiusPx + bossR;
        const float d2 = dx * dx + dy * dy;
        if (d2 > hitR * hitR) continue;

        const float dist = std::max(1.0f, std::sqrt(d2));
        const float nx = dx / dist;
        const float ny = dy / dist;
        world.applyBallImpulse(i, nx * 3.4f, ny * 3.4f);
        ballHitCooldowns_[i] = kBossHitCooldownSec;

        const float spdPx = std::hypot(ball.vxPx, ball.vyPx);
        const float velFactor = clampf(0.85f + spdPx / 520.0f, 0.85f, 1.50f);
        const float ballKindMult = (ball.type == BallType::Mini) ? 0.65f
                                 : ((ball.type == BallType::Iron) ? 1.15f : 1.0f);
        const bool isCrit = mods.glassCritEnabled && (spdPx >= 300.0f);
        const float critMult = isCrit ? 3.0f : 1.0f;

        const float rawDmg = mods.baseBallDamage * mods.tableMult * mods.comboMult *
                             mods.starterBallMult * mods.relicAndSynergyMult *
                             velFactor * ballKindMult * critMult;
        const int maxSingleHit = (isCrit || mods.leadCoreHeavy) ? 95 : 65;
        const int dmg = std::min(maxSingleHit, std::max(6, static_cast<int>(std::lround(rawDmg))));
        const int applied = std::min(hp_, dmg);
        hp_ -= applied;
        hitFlashTimer_ = 0.14f;
        out.bossDamageDealt += applied;
        out.xpEarned += std::max(4, applied / 4);
        out.coinsEarned += 2;

        const float inten = clampf(0.75f + static_cast<float>(dmg) / 85.0f, 0.8f, 2.2f);
        const uint8_t tag = static_cast<uint8_t>((static_cast<uint8_t>(ball.type) & 0x3u) |
                                                 (isCrit ? 0x4u : 0x0u) |
                                                 (mods.powerupTagMask & 0x8u));
        bus.push({EventType::BossDamaged, xPx_, yPx_, inten, dmg, tag});

        if (hp_ <= 0) {
            openVictoryPortal();
            out.bossDefeatedNow = true;
            break;
        }
    }
}

} // namespace core
