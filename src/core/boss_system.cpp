#include "core/boss_system.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

} // namespace

void BossSystem::reset() {
    def_ = &data::kBossCatalog[0];
    active_ = false;
    defeated_ = false;
    portalOpen_ = false;
    enraged_ = false;
    useSecondaryNext_ = false;
    hp_ = 0;
    maxHp_ = 1;
    bossStage_ = 1;
    warpBlinkTimer_ = 0.0f;
    warpOnRight_ = false;
    xPx_ = kPortalXPx;
    yPx_ = kPortalYPx;
    moveTime_ = 0.0f;
    spawnGraceTimer_ = 0.0f;
    stunTimer_ = 0.0f;
    hitFlashTimer_ = 0.0f;
    attackCooldown_ = 4.0f;
    telegraphTimer_ = 0.0f;
    pendingAttack_ = data::BossAttackKind::ChargedBarrier;
    flipperJamTimer_ = 0.0f;
    ironGateTimer_ = 0.0f;
    ironGateXPx_ = kPortalXPx;
    ironGatePhase_ = 0.0f;
    ironGateCooldown_ = 0.0f;
    portalAutoTimer_ = 0.0f;
    portalAnimRad_ = 0.0f;
    for (int i = 0; i < cfg::kMaxBarriers; ++i) barriers_[i] = {};
    for (int i = 0; i < cfg::kMaxMinions; ++i) minions_[i] = {};
    for (int i = 0; i < cfg::kMaxBalls; ++i) ballHitCooldowns_[i] = 0.0f;
}

void BossSystem::startEncounter(data::BossId id, int floorNum, bool enragedBarrier, bool oneHitBarriers) {
    reset();
    def_ = &data::getBossDef(id);
    active_ = true;
    enraged_ = enragedBarrier;
    maxHp_ = def_->baseHp + std::max(0, floorNum - 1) * def_->hpPerFloor;
    hp_ = maxHp_;
    xPx_ = def_->homeXPx;
    yPx_ = def_->homeYPx;
    spawnGraceTimer_ = kSpawnGraceSec;
    attackCooldown_ = def_->attackCooldownSec * 0.65f;
    if (enragedBarrier) {
        spawnBarrier(119.0f, 192.0f, oneHitBarriers ? 1 : 2);
    }
}

float BossSystem::telegraphProgress01() const {
    if (telegraphTimer_ <= 0.0f || !def_ || def_->telegraphSec <= 0.001f) return 0.0f;
    return clampf(1.0f - (telegraphTimer_ / def_->telegraphSec), 0.0f, 1.0f);
}

void BossSystem::openVictoryPortal() {
    defeated_ = true;
    portalOpen_ = true;
    telegraphTimer_ = 0.0f;
    flipperJamTimer_ = 0.0f;
    ironGateTimer_ = 0.0f;
    portalAutoTimer_ = 0.0f;
    for (int i = 0; i < cfg::kMaxBarriers; ++i) barriers_[i].active = false;
    for (int i = 0; i < cfg::kMaxMinions; ++i) minions_[i].active = false;
}

int BossSystem::dealExternalDamage(int dmg, float srcX, float srcY, uint8_t tag, EventBus& bus) {
    if (!active_ || defeated_ || spawnGraceTimer_ > 0.0f || dmg <= 0) return 0;
    const int applied = std::min(hp_, dmg);
    hp_ -= applied;
    hitFlashTimer_ = 0.14f;
    const float inten = clampf(0.75f + static_cast<float>(applied) / 85.0f, 0.8f, 2.2f);
    bus.push({EventType::BossDamaged, srcX, srcY, inten, applied, static_cast<uint8_t>(tag | 0x8u)});
    if (hp_ <= 0) openVictoryPortal();
    return applied;
}

bool BossSystem::shockNearestMinion(int dmg, float srcX, float srcY, EventBus& bus, BossStepResult& out) {
    if (!active_ || defeated_ || spawnGraceTimer_ > 0.0f) return false;
    int bestIdx = -1;
    float bestD2 = 1e9f;
    for (int i = 0; i < cfg::kMaxMinions; ++i) {
        if (!minions_[i].active) continue;
        const float dx = minions_[i].xPx - srcX;
        const float dy = minions_[i].yPx - srcY;
        const float d2 = dx * dx + dy * dy;
        if (d2 < bestD2) { bestD2 = d2; bestIdx = i; }
    }
    if (bestIdx >= 0) {
        minions_[bestIdx].active = false;
        out.minionsKilled += 1;
        out.xpEarned += 18;
        out.coinsEarned += 6;
        out.cardShardsEarned += 1;
        bus.push({EventType::MinionKilled, minions_[bestIdx].xPx, minions_[bestIdx].yPx, 1.0f, 1, 1});
        return true;
    }
    if (dmg > 0) {
        out.bossDamageDealt += dealExternalDamage(dmg, xPx_, yPx_, 0x1u, bus);
        if (defeated_) out.bossDefeatedNow = true;
        return true;
    }
    return false;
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
    if (count >= 4) return;
    for (int i = 0; i < cfg::kMaxMinions; ++i) {
        if (minions_[i].active) continue;
        minions_[i] = {true, xPx, yPx, vxPx, vyPx, 9.0f, 0.0f, 0.0f};
        return;
    }
}

void BossSystem::executeAttack(data::BossAttackKind kind, const BossDamageModifiers& mods, EventBus& bus, Rng& rng) {
    const int barrierHp = mods.oneHitBarriers ? 1 : 2;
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
            bus.push({EventType::BarrierHit, xPx_, yPx_, 0.9f, activeCount, 10});
            break;
        }
        case data::BossAttackKind::MinionWave: {
            const float dir = rng.chance(0.5f) ? 1.0f : -1.0f;
            spawnMinion(72.0f, 180.0f, 44.0f * dir, 24.0f);
            spawnMinion(166.0f, 180.0f, -44.0f * dir, -24.0f);
            bus.push({EventType::UiClick, xPx_, yPx_, 0.9f, 2, 10});
            break;
        }
        case data::BossAttackKind::FlipperJamPulse:
            flipperJamTimer_ = 2.0f;
            bus.push({EventType::NudgeWarn, xPx_, yPx_, 0.9f, 0, 10});
            break;
        case data::BossAttackKind::IronGateSweep:
            ironGateTimer_ = 3.2f;
            ironGatePhase_ = 0.0f;
            ironGateXPx_ = 119.0f;
            bus.push({EventType::BarrierHit, 119.0f, kIronGateYPx, 1.0f, 0, 10});
            break;
    }
}

void BossSystem::updateMovement(float dtSec, EventBus& bus) {
    if (stunTimer_ > 0.0f || !def_) return;
    moveTime_ += dtSec * def_->moveSpeed;
    float tx = def_->homeXPx;
    float ty = def_->homeYPx;
    switch (def_->pattern) {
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
            if (warpBlinkTimer_ >= 3.4f) {
                warpBlinkTimer_ = 0.0f;
                bus.push({EventType::PortalEntered, xPx_, yPx_, 0.9f, 0, 3});
                warpOnRight_ = !warpOnRight_;
                const float nx = warpOnRight_ ? 174.0f : 64.0f;
                xPx_ = nx;
                yPx_ = 118.0f;
                bus.push({EventType::PortalEntered, xPx_, yPx_, 1.1f, 1, 3});
                return;
            }
            const float anchorX = warpOnRight_ ? 174.0f : 64.0f;
            tx = anchorX + std::sin(moveTime_ * 1.8f) * 14.0f;
            ty = 118.0f + std::cos(moveTime_ * 2.2f) * 10.0f;
            break;
        }
    }
    xPx_ = clampf(tx, 48.0f, 190.0f);
    yPx_ = clampf(ty, 92.0f, 176.0f);
}

BossStepResult BossSystem::update(float dtSec, PinballWorld& world, const BossDamageModifiers& mods,
                                  EventBus& bus, Rng& rng) {
    BossStepResult out{};
    if (!active_) return out;

    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        ballHitCooldowns_[i] = std::max(0.0f, ballHitCooldowns_[i] - dtSec);
    }
    hitFlashTimer_ = std::max(0.0f, hitFlashTimer_ - dtSec);

    if (portalOpen_) {
        portalAnimRad_ += dtSec * 3.8f;
        portalAutoTimer_ += dtSec;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const BallSnapshot& b = world.ball(i);
            if (!b.active || !b.inPlayfield || b.captured || b.onRail || b.rescuing) continue;
            const float dx = kPortalXPx - b.xPx;
            const float dy = kPortalYPx - b.yPx;
            const float dist = std::hypot(dx, dy);
            if (dist <= 18.0f) {
                bus.push({EventType::PortalEntered, kPortalXPx, kPortalYPx, 1.4f, 1, 2});
                world.clearBalls();
                active_ = false;
                out.portalEntered = true;
                return out;
            }
            if (dist <= 110.0f && dist > 1.0f) {
                world.applyBallImpulse(i, (dx / dist) * 0.22f, (dy / dist) * 0.22f);
            }
        }
        if (portalAutoTimer_ >= 2.5f) {
            bus.push({EventType::PortalEntered, kPortalXPx, kPortalYPx, 1.4f, 1, 2});
            world.clearBalls();
            active_ = false;
            out.portalEntered = true;
        }
        return out;
    }

    spawnGraceTimer_ = std::max(0.0f, spawnGraceTimer_ - dtSec);
    stunTimer_ = std::max(0.0f, stunTimer_ - dtSec);
    flipperJamTimer_ = std::max(0.0f, flipperJamTimer_ - dtSec);
    ironGateCooldown_ = std::max(0.0f, ironGateCooldown_ - dtSec);
    if (ironGateTimer_ > 0.0f) {
        ironGateTimer_ = std::max(0.0f, ironGateTimer_ - dtSec);
        ironGatePhase_ += dtSec * 3.4f;
        ironGateXPx_ = 119.0f + std::sin(ironGatePhase_) * 45.0f;
    }
    for (int i = 0; i < cfg::kMaxBarriers; ++i) {
        barriers_[i].flashTimer = std::max(0.0f, barriers_[i].flashTimer - dtSec);
        barriers_[i].hitCooldown = std::max(0.0f, barriers_[i].hitCooldown - dtSec);
        if (barriers_[i].active && !defeated_ && spawnGraceTimer_ <= 0.0f && stunTimer_ <= 0.0f) {
            barriers_[i].ageSec += dtSec;
            if (barriers_[i].ageSec >= 5.0f) {
                barriers_[i].ageSec = 0.0f;
                barriers_[i].flashTimer = 0.25f;
                flipperJamTimer_ = std::max(flipperJamTimer_, 1.5f);
                spawnMinion(barriers_[i].xPx, std::min(240.0f, barriers_[i].yPx + 14.0f),
                            rng.chance(0.5f) ? 46.0f : -46.0f, 26.0f);
                bus.push({EventType::NudgeWarn, barriers_[i].xPx, barriers_[i].yPx, 1.15f, i, 11});
            }
        }
    }

    updateMovement(dtSec, bus);

    if (def_->isFinalBoss && !defeated_ && spawnGraceTimer_ <= 0.0f) {
        const float ratio = hp01();
        if (bossStage_ == 1 && ratio <= 0.66f) {
            bossStage_ = 2;
            spawnMinion(64.0f, 178.0f, 50.0f, 26.0f);
            spawnMinion(174.0f, 178.0f, -50.0f, 26.0f);
            attackCooldown_ = std::min(attackCooldown_, def_->attackCooldownSec * 0.72f);
            bus.push({EventType::BarrierShattered, xPx_, yPx_, 1.25f, 2, 12});
        } else if (bossStage_ == 2 && ratio <= 0.33f) {
            bossStage_ = 3;
            int spawned = 0;
            while (world.activeBallCount() < 3 && world.activeBallCount() < cfg::kMaxBalls) {
                const float vx = (spawned % 2 == 0) ? -2.4f : 2.4f;
                world.spawnPlayfieldBall(88.0f + static_cast<float>(spawned) * 30.0f, 200.0f,
                                         vx, -4.5f, BallType::Volt, false);
                ++spawned;
            }
            attackCooldown_ = std::min(attackCooldown_, def_->attackCooldownSec * 0.60f);
            bus.push({EventType::CardCast, xPx_, yPx_, 1.4f, 3, 6});
        }
    }

    if (stunTimer_ <= 0.0f && spawnGraceTimer_ <= 0.0f) {
        if (telegraphTimer_ > 0.0f) {
            telegraphTimer_ = std::max(0.0f, telegraphTimer_ - dtSec);
            if (telegraphTimer_ == 0.0f) {
                executeAttack(pendingAttack_, mods, bus, rng);
                const float stageMult = (def_->isFinalBoss && bossStage_ == 3) ? 0.60f
                                      : ((def_->isFinalBoss && bossStage_ == 2) ? 0.72f : 1.0f);
                attackCooldown_ = def_->attackCooldownSec * stageMult;
            }
        } else {
            attackCooldown_ -= dtSec;
            if (attackCooldown_ <= 0.0f) {
                pendingAttack_ = useSecondaryNext_ ? def_->secondaryAttack : def_->primaryAttack;
                useSecondaryNext_ = !useSecondaryNext_;
                telegraphTimer_ = def_->telegraphSec;
            }
        }
    }

    resolveBarriers(world, mods, bus, out);
    resolveIronGate(world, bus);
    resolveMinions(dtSec, world, mods, bus, out);
    resolveBossHull(world, mods, bus, out);
    return out;
}

} // namespace core
