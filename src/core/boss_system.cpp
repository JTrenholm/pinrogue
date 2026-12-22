#include "core/boss_system.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(hi, v));
}

}

void BossSystem::reset() {
    def_ = &data::kBossCatalog[0];
    active_ = false; encounterOnly_ = false; defeated_ = false; portalOpen_ = false; enraged_ = false;
    useSecondaryNext_ = false; hardMode_ = false; pendingWave3Meltdown_ = false;
    hp_ = 0; maxHp_ = 1; bossStage_ = 1; bossWave_ = 1; bossMaxWaves_ = 1;
    waveTransitionTimer_ = 0.0f; warpBlinkTimer_ = 0.0f; warpOnRight_ = false;
    xPx_ = mirrorTwinXPx_ = kPortalXPx;
    yPx_ = mirrorTwinYPx_ = kPortalYPx;
    moveTime_ = 0.0f;
    spawnGraceTimer_ = 0.0f;
    stunTimer_ = 0.0f;
    hitFlashTimer_ = 0.0f;
    attackCooldown_ = 4.0f;
    telegraphTimer_ = 0.0f;
    pendingAttack_ = data::BossAttackKind::ChargedBarrier;
    shieldPlatesMask_ = 0;
    shieldPlateAngle_ = 0.0f;
    shieldCritWindowTimer_ = 0.0f;
    siphonTimer_ = 0.0f;
    siphonTickAccum_ = 0.0f;
    slowFactor_ = 1.0f;
    slowTimer_ = 0.0f;
    flipperJamTimer_ = 0.0f;
    ironGateTimer_ = 0.0f;
    ironGateXPx_ = kPortalXPx;
    ironGatePhase_ = 0.0f;
    ironGateCooldown_ = 0.0f;
    portalAutoTimer_ = 0.0f;
    portalAnimRad_ = 0.0f;
    for (int i = 0; i < cfg::kMaxBarriers; ++i) barriers_[i] = {};
    for (int i = 0; i < cfg::kMaxMinions; ++i) minions_[i] = {};
    for (int i = 0; i < kMaxHazardOrbs; ++i) hazardOrbs_[i] = {};
    for (int i = 0; i < cfg::kMaxBalls; ++i) ballHitCooldowns_[i] = 0.0f;
}

const char* BossSystem::waveTitle() const {
    if (bossWave_ == 1) return "ARMORED SHELL";
    if (bossWave_ == 2) return "ASTRAL ENGINE";
    return "TRUE MELTDOWN";
}

void BossSystem::startEncounter(data::BossId id, int floorNum, bool enragedBarrier,
                                bool oneHitBarriers, bool hardMode) {
    reset();
    def_ = &data::getBossDef(id);
    active_ = true;
    enraged_ = enragedBarrier;
    hardMode_ = hardMode;
    const int f = std::max(0, floorNum - 1);
    if (def_->isFinalBoss) {
        if (hardMode) {
            bossMaxWaves_ = 3;
            bossWave_ = 1;
            maxHp_ = 2300 + std::max(0, floorNum - 20) * 140;
        } else {
            bossMaxWaves_ = 1;
            bossWave_ = 1;
            maxHp_ = 4800 + std::max(0, floorNum - 20) * 320;
        }
    } else {
        const int stdHp = 420 + f * 105 + f * f * 4;
        const int baseHp = def_->isMegaBoss
            ? static_cast<int>(std::lround(static_cast<float>(stdHp) * 1.40f))
            : stdHp;
        maxHp_ = hardMode ? static_cast<int>(std::lround(static_cast<float>(baseHp) * 1.45f)) : baseHp;
    }
    hp_ = maxHp_;
    xPx_ = mirrorTwinXPx_ = def_->homeXPx;
    yPx_ = mirrorTwinYPx_ = def_->homeYPx;
    spawnGraceTimer_ = kSpawnGraceSec;
    attackCooldown_ = def_->attackCooldownSec * clampf(0.65f - static_cast<float>(f) * 0.015f, 0.40f, 0.65f);
    if (isMultiWave()) {
        const int barHp = oneHitBarriers ? 2 : 3;
        spawnBarrier(80.0f, 190.0f, barHp);
        spawnBarrier(158.0f, 190.0f, barHp);
    } else if (def_->primaryAttack == data::BossAttackKind::ShieldPlates) {
        shieldPlatesMask_ = 0x7u;
        if (enragedBarrier) spawnBarrier(119.0f, 192.0f, oneHitBarriers ? 1 : 2);
    } else if (enragedBarrier || def_->isMegaBoss || floorNum >= 5) {
        const int barHp = oneHitBarriers ? 1 : ((def_->isMegaBoss || floorNum >= 9 || enragedBarrier) ? 2 : 1);
        if (def_->isMegaBoss && floorNum >= 8) {
            spawnBarrier(84.0f, 192.0f, barHp);
            spawnBarrier(154.0f, 192.0f, barHp);
        } else {
            spawnBarrier(119.0f, 192.0f, barHp);
        }
    }
}

void BossSystem::startEncounterSwarm() {
    reset();
    active_ = true;
    encounterOnly_ = true;
}

void BossSystem::spawnEncounterMinion(float xPx, float yPx, float vxPx, float vyPx) {
    if (active_) spawnMinion(xPx, yPx, vxPx, vyPx);
}

void BossSystem::spawnEncounterMortar(float xPx, float yPx, float vxPx, float vyPx) {
    if (active_) spawnHazardOrb(xPx, yPx, vxPx, vyPx);
}

void BossSystem::applySlow(float factor, float durationSec) {
    slowFactor_ = std::min(slowFactor_, clampf(factor, 0.35f, 1.0f));
    slowTimer_ = std::max(slowTimer_, durationSec);
}

void BossSystem::stunBoss(float durationSec) {
    if (!active_ || encounterOnly_ || defeated_) return;
    stunTimer_ = std::max(stunTimer_, durationSec);
    telegraphTimer_ = 0.0f;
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
    for (int i = 0; i < kMaxHazardOrbs; ++i) hazardOrbs_[i].active = false;
    shieldPlatesMask_ = 0;
    siphonTimer_ = 0.0f;
}

int BossSystem::dealExternalDamage(int dmg, float srcX, float srcY, uint8_t tag, EventBus& bus) {
    if (!active_ || encounterOnly_ || defeated_ || isSpawning() || dmg <= 0) return 0;
    const int hitCap = std::max(28, std::min(550, static_cast<int>(std::lround(static_cast<float>(maxHp_) * 0.28f))));
    const int applied = std::min(hp_, std::min(dmg, hitCap));
    hp_ -= applied;
    hitFlashTimer_ = 0.14f;
    const float inten = clampf(0.75f + static_cast<float>(applied) / 85.0f, 0.8f, 2.2f);
    bus.push({EventType::BossDamaged, srcX, srcY, inten, applied, static_cast<uint8_t>(tag | 0x8u)});
    if (hp_ <= 0) handleHpDepleted(bus);
    return applied;
}

bool BossSystem::shockNearestMinion(int dmg, float srcX, float srcY, EventBus& bus, BossStepResult& out) {
    if (!active_ || defeated_ || isSpawning()) return false;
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
        out.xpEarned += 6;
        out.coinsEarned += 1;
        out.cardShardsEarned += 1;
        bus.push({EventType::MinionKilled, minions_[bestIdx].xPx, minions_[bestIdx].yPx, 1.0f, 1, 1});
        return true;
    }
    if (dmg > 0 && !encounterOnly_) {
        const int applied = dealExternalDamage(dmg, xPx_, yPx_, 0x1u, bus);
        out.bossDamageDealt += applied;
        out.maxSingleHit = std::max(out.maxSingleHit, applied);
        if (defeated_) out.bossDefeatedNow = true;
        return true;
    }
    return false;
}

BossStepResult BossSystem::update(float dtSec, PinballWorld& world, const BossDamageModifiers& mods,
                                  EventBus& bus, Rng& rng) {
    BossStepResult out{};
    if (!active_) return out;

    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        ballHitCooldowns_[i] = std::max(0.0f, ballHitCooldowns_[i] - dtSec);
    }
    hitFlashTimer_ = std::max(0.0f, hitFlashTimer_ - dtSec);
    if (slowTimer_ > 0.0f) {
        slowTimer_ = std::max(0.0f, slowTimer_ - dtSec);
        if (slowTimer_ == 0.0f) slowFactor_ = 1.0f;
    }
    const float effDt = dtSec * slowFactor_;

    if (encounterOnly_) {
        resolveMinions(effDt, world, mods, bus, out);
        resolveHazardOrbs(effDt, world, bus, out);
        return out;
    }

    if (!def_) def_ = &data::kBossCatalog[0];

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
    if (waveTransitionTimer_ > 0.0f) {
        waveTransitionTimer_ = std::max(0.0f, waveTransitionTimer_ - dtSec);
        if (waveTransitionTimer_ == 0.0f && pendingWave3Meltdown_) {
            pendingWave3Meltdown_ = false;
            bossStage_ = 3;
            BallType mbType = BallType::Silver;
            for (int bi = 0; bi < world.maxBalls(); ++bi) {
                const auto& b = world.ball(bi);
                if (b.active && b.type != BallType::Mini) { mbType = b.type; break; }
            }
            int spawned = 0;
            while (world.activeBallCount() < 3 && world.activeBallCount() < cfg::kMaxBalls) {
                world.spawnPlayfieldBall(88.0f + static_cast<float>(spawned) * 30.0f, 200.0f,
                                         (spawned % 2 == 0) ? -2.4f : 2.4f, -4.5f, mbType, false);
                ++spawned;
            }
            spawnBarrier(80.0f, 190.0f, mods.oneHitBarriers ? 1 : 2);
            spawnBarrier(158.0f, 190.0f, mods.oneHitBarriers ? 1 : 2);
            spawnMinion(64.0f, 178.0f, 52.0f, 26.0f);
            spawnMinion(174.0f, 178.0f, -52.0f, 26.0f);
            bus.push({EventType::CardCast, xPx_, yPx_, 1.5f, 3, 6});
        }
    }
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
        if (barriers_[i].active && !defeated_ && !isSpawning() && stunTimer_ <= 0.0f) {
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

    updateMovement(effDt, bus);
    resolveShieldPlates(effDt, world, bus, out);
    resolveSiphon(effDt, world, bus, out);

    if (def_->isFinalBoss && !isMultiWave() && !defeated_ && !isSpawning()) {
        const float ratio = hp01();
        if (bossStage_ == 1 && ratio <= 0.66f) {
            bossStage_ = 2;
            spawnMinion(64.0f, 178.0f, 50.0f, 26.0f);
            spawnMinion(174.0f, 178.0f, -50.0f, 26.0f);
            attackCooldown_ = std::min(attackCooldown_, def_->attackCooldownSec * 0.72f);
            bus.push({EventType::BarrierShattered, xPx_, yPx_, 1.25f, 2, 12});
        } else if (bossStage_ == 2 && ratio <= 0.33f) {
            bossStage_ = 3;
            BallType mbType = BallType::Silver;
            for (int bi = 0; bi < world.maxBalls(); ++bi) {
                const auto& b = world.ball(bi);
                if (b.active && b.type != BallType::Mini) { mbType = b.type; break; }
            }
            int spawned = 0;
            while (world.activeBallCount() < 3 && world.activeBallCount() < cfg::kMaxBalls) {
                const float vx = (spawned % 2 == 0) ? -2.4f : 2.4f;
                world.spawnPlayfieldBall(88.0f + static_cast<float>(spawned) * 30.0f, 200.0f,
                                         vx, -4.5f, mbType, false);
                ++spawned;
            }
            attackCooldown_ = std::min(attackCooldown_, def_->attackCooldownSec * 0.60f);
            bus.push({EventType::CardCast, xPx_, yPx_, 1.4f, 3, 6});
        }
    }

    if (stunTimer_ <= 0.0f && !isSpawning()) {
        if (telegraphTimer_ > 0.0f) {
            telegraphTimer_ = std::max(0.0f, telegraphTimer_ - dtSec);
            if (telegraphTimer_ == 0.0f) {
                executeAttack(pendingAttack_, mods, bus, rng);
                const float hpTempo = def_->isFinalBoss ? 1.0f
                    : clampf(1.04f - (static_cast<float>(maxHp_) / 6500.0f), 0.64f, 1.0f);
                const float stageMult = isMultiWave()
                    ? ((bossWave_ == 3) ? 0.55f : ((bossWave_ == 2) ? 0.72f : 0.90f))
                    : ((def_->isFinalBoss && bossStage_ == 3) ? 0.60f
                      : ((def_->isFinalBoss && bossStage_ == 2) ? 0.72f : hpTempo));
                attackCooldown_ = def_->attackCooldownSec * stageMult;
            }
        } else {
            attackCooldown_ -= dtSec;
            if (attackCooldown_ <= 0.0f) {
                if (isMultiWave()) {
                    if (bossWave_ == 1) {
                        pendingAttack_ = useSecondaryNext_ ? data::BossAttackKind::IronGateSweep : data::BossAttackKind::ChargedBarrier;
                    } else if (bossWave_ == 2) {
                        pendingAttack_ = useSecondaryNext_ ? data::BossAttackKind::FlipperJamPulse : data::BossAttackKind::MinionWave;
                    } else {
                        const int pick = rng.rangeInt(0, 2);
                        pendingAttack_ = (pick == 0) ? data::BossAttackKind::ChargedBarrier
                                       : ((pick == 1) ? data::BossAttackKind::MinionWave : data::BossAttackKind::FlipperJamPulse);
                    }
                } else {
                    pendingAttack_ = useSecondaryNext_ ? def_->secondaryAttack : def_->primaryAttack;
                }
                useSecondaryNext_ = !useSecondaryNext_;
                telegraphTimer_ = def_->telegraphSec;
            }
        }
    }

    const int preWave = bossWave_;
    resolveBarriers(world, mods, bus, out);
    resolveIronGate(world, bus);
    resolveMinions(effDt, world, mods, bus, out);
    resolveHazardOrbs(effDt, world, bus, out);
    resolveBossHull(world, mods, bus, rng, out);
    if (bossWave_ != preWave) out.waveClearedNow = true;
    return out;
}

}
