#include "core/boss_system.h"

#include <algorithm>
#include <cmath>

namespace core {

void BossSystem::spawnHazardOrb(float xPx, float yPx, float vxPx, float vyPx) {
    for (int i = 0; i < kMaxHazardOrbs; ++i) {
        if (hazardOrbs_[i].active) continue;
        hazardOrbs_[i] = {true, xPx, yPx, vxPx, vyPx, 7.5f, 0.0f};
        return;
    }
}

int BossSystem::damageAllBarriers(int dmg, EventBus& bus, BossStepResult& out) {
    if (!active_ || encounterOnly_ || defeated_ || dmg <= 0) return 0;
    int broken = 0;
    for (int i = 0; i < cfg::kMaxBarriers; ++i) {
        BossBarrier& b = barriers_[i];
        if (!b.active) continue;
        b.hp -= dmg;
        b.flashTimer = 0.18f;
        if (b.hp <= 0) {
            b.active = false;
            ++broken;
            out.barriersBroken += 1;
            out.xpEarned += 18;
            bus.push({EventType::BarrierShattered, b.xPx, b.yPx, 1.1f, i, 10});
        } else {
            bus.push({EventType::BarrierHit, b.xPx, b.yPx, 0.9f, b.hp, 10});
        }
    }
    if (broken > 0 && !encounterOnly_) {
        stunTimer_ = std::max(stunTimer_, 2.0f);
        telegraphTimer_ = 0.0f;
    }
    return broken;
}

int BossSystem::executeAllMinions(int dmgPerMinion, EventBus& bus, BossStepResult& out) {
    if (!active_ || defeated_) return 0;
    int killed = 0;
    for (int i = 0; i < cfg::kMaxMinions; ++i) {
        if (!minions_[i].active) continue;
        const float mx = minions_[i].xPx, my = minions_[i].yPx;
        minions_[i].active = false;
        ++killed;
        out.minionsKilled += 1;
        out.xpEarned += 6;
        out.coinsEarned += 1;
        out.cardShardsEarned += 1;
        bus.push({EventType::MinionKilled, mx, my, 1.1f, 1, 1});
    }
    if (killed > 0 && dmgPerMinion > 0 && !encounterOnly_) {
        const int applied = dealExternalDamage(killed * dmgPerMinion, xPx_, yPx_, 0x4u, bus);
        out.bossDamageDealt += applied;
        out.maxSingleHit = std::max(out.maxSingleHit, applied);
        if (defeated_) out.bossDefeatedNow = true;
    }
    return killed;
}

void BossSystem::resolveShieldPlates(float dtSec, PinballWorld& world, EventBus& bus, BossStepResult& out) {
    shieldCritWindowTimer_ = std::max(0.0f, shieldCritWindowTimer_ - dtSec);
    if (!active_ || shieldPlatesMask_ == 0 || defeated_ || encounterOnly_) return;
    shieldPlateAngle_ += dtSec * 1.8f;
    const float orbitR = radiusPx() + 13.0f;

    for (int p = 0; p < 3; ++p) {
        if ((shieldPlatesMask_ & (1u << p)) == 0u) continue;
        const float ang = shieldPlateAngle_ + static_cast<float>(p) * 2.0943951f;
        const float px = xPx_ + std::cos(ang) * orbitR;
        const float py = yPx_ + std::sin(ang) * orbitR;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const BallSnapshot& ball = world.ball(i);
            if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
            const float dx = ball.xPx - px, dy = ball.yPx - py;
            const float hitR = ball.radiusPx + 8.5f;
            if (dx * dx + dy * dy > hitR * hitR) continue;
            const float len = std::max(1.0f, std::hypot(dx, dy));
            world.applyBallImpulse(i, (dx / len) * 2.4f, (dy / len) * 2.4f);
            shieldPlatesMask_ &= static_cast<uint8_t>(~(1u << p));
            out.xpEarned += 15;
            bus.push({EventType::BarrierShattered, px, py, 1.0f, p, 10});
            if (shieldPlatesMask_ == 0) {
                shieldCritWindowTimer_ = 4.0f;
                stunTimer_ = std::max(stunTimer_, 1.5f);
                telegraphTimer_ = 0.0f;
                bus.push({EventType::CardCast, xPx_, yPx_, 1.25f, 0, 10});
            }
            break;
        }
    }
}

void BossSystem::resolveSiphon(float dtSec, PinballWorld& world, EventBus& bus, BossStepResult& out) {
    if (siphonTimer_ <= 0.0f || defeated_ || encounterOnly_) return;
    siphonTimer_ = std::max(0.0f, siphonTimer_ - dtSec);
    if (stunTimer_ > 0.0f) return;

    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& b = world.ball(i);
        if (!b.active || !b.inPlayfield || b.captured || b.onRail || b.rescuing) continue;
        const float dx = xPx_ - b.xPx, dy = yPx_ - b.yPx;
        const float dist = std::hypot(dx, dy);
        if (dist > 14.0f && dist <= 135.0f) {
            world.applyBallImpulse(i, (dx / dist) * 0.065f, (dy / dist) * 0.065f);
        }
    }
    siphonTickAccum_ += dtSec;
    if (siphonTickAccum_ >= 0.90f) {
        siphonTickAccum_ -= 0.90f;
        out.coinsDrained += 2;
        out.siphonTriggered = true;
        bus.push({EventType::NudgeWarn, xPx_, yPx_, 0.9f, 2, 12});
    }
}

void BossSystem::resolveIronGate(PinballWorld& world, EventBus& bus) {
    if (ironGateTimer_ <= 0.0f || ironGateCooldown_ > 0.0f) return;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& ball = world.ball(i);
        if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
        const float cx = std::max(ironGateXPx_ - 22.0f, std::min(ironGateXPx_ + 22.0f, ball.xPx));
        const float cy = std::max(kIronGateYPx - 5.0f, std::min(kIronGateYPx + 5.0f, ball.yPx));
        const float dx = ball.xPx - cx, dy = ball.yPx - cy;
        const float r = ball.radiusPx + 1.0f;
        if (dx * dx + dy * dy > r * r) continue;
        const float d = std::sqrt(dx * dx + dy * dy);
        const float nx = (d > 0.001f) ? (dx / d) : 0.0f;
        const float ny = (d > 0.001f) ? (dy / d) : ((ball.yPx >= kIronGateYPx) ? 1.0f : -1.0f);
        world.applyBallImpulse(i, nx * 2.6f, (ny >= 0.0f ? 1.0f : -1.0f) * 2.8f);
        ironGateCooldown_ = 0.14f;
        bus.push({EventType::BarrierHit, ironGateXPx_, kIronGateYPx, 0.85f, 1, 10});
        break;
    }
}

void BossSystem::resolveHazardOrbs(float dtSec, PinballWorld& world, EventBus& bus, BossStepResult& out) {
    for (int h = 0; h < kMaxHazardOrbs; ++h) {
        HazardOrb& orb = hazardOrbs_[h];
        if (!orb.active) continue;
        orb.hitCooldown = std::max(0.0f, orb.hitCooldown - dtSec);
        orb.xPx += orb.vxPx * dtSec;
        orb.yPx += orb.vyPx * dtSec;
        if (orb.xPx < 24.0f) { orb.xPx = 24.0f; orb.vxPx = std::fabs(orb.vxPx); }
        if (orb.xPx > 214.0f) { orb.xPx = 214.0f; orb.vxPx = -std::fabs(orb.vxPx); }
        if (orb.yPx > static_cast<float>(world.table().boardH) - 24.0f) { orb.active = false; continue; }
        if (orb.hitCooldown > 0.0f) continue;

        for (int i = 0; i < world.maxBalls(); ++i) {
            const BallSnapshot& b = world.ball(i);
            if (!b.active || !b.inPlayfield || b.captured || b.onRail || b.rescuing) continue;
            const float dx = b.xPx - orb.xPx, dy = b.yPx - orb.yPx;
            const float hitR = b.radiusPx + orb.radiusPx;
            if (dx * dx + dy * dy > hitR * hitR) continue;
            const float len = std::max(1.0f, std::hypot(dx, dy));
            world.applyBallImpulse(i, (dx / len) * 2.0f, (dy / len) * 2.0f);
            orb.active = false;
            out.xpEarned += 6;
            out.mortarHitsOnBoss += 1;
            bus.push({EventType::BarrierShattered, orb.xPx, orb.yPx, 1.0f, h, 11});
            if (!encounterOnly_ && !defeated_) {
                const int dealt = dealExternalDamage(28, xPx_, yPx_, 0x2u, bus);
                out.bossDamageDealt += dealt;
                out.maxSingleHit = std::max(out.maxSingleHit, dealt);
                if (defeated_) out.bossDefeatedNow = true;
            }
            break;
        }
    }
}

}
