#include "core/game_state.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

const BallSnapshot* findPlayfieldBall(const PinballWorld& world) {
    const BallSnapshot* best = nullptr;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& b = world.ball(i);
        if (b.active && b.inPlayfield && !b.captured && (!best || b.yPx > best->yPx)) best = &b;
    }
    return best;
}

} // namespace

RunChallengeSnapshot GameState::buildChallengeSnapshot() const {
    const ActiveRunSave& r = run();
    RunChallengeSnapshot snap{};
    snap.runMultiballs = r.runMultiballs;
    snap.runSacrifices = r.runDivesUsed;
    int cursed = 0;
    for (int i = 0; i < r.relicCount; ++i) {
        if (const auto* d = data::findItemById(r.relicIds[i])) {
            if (d->kind == data::ItemKind::CursedRelic || d->rarity == data::ItemRarity::Cursed) ++cursed;
        }
    }
    for (int i = 0; i < r.handCardCount; ++i) {
        if (const auto* d = data::findItemById(r.handCardIds[i])) {
            if (d->rarity == data::ItemRarity::Cursed) ++cursed;
        }
    }
    snap.runCursedRelics = cursed;
    snap.runSynergyTier4 = r.runSynergyTier4Hit;
    return snap;
}

void GameState::checkChallengesAndPersist() {
    if (!slot_) return;
    if (evaluateChallenges(*slot_, buildChallengeSnapshot(), toasts_)) {
        persistCheckpoint();
    }
}

void GameState::addChargeAll(float delta) {
    const int count = run().handCardCount;
    for (int i = 0; i < count && i < data::kMaxHandCards; ++i) {
        handCharge01_[i] = std::min(1.0f, handCharge01_[i] + delta);
    }
}

void GameState::addXp(int rawXp) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    float mult = mut.xpMult;
    if (phase() == RunPhase::PrepBalls && r.dread01 >= 0.50f) mult *= 0.70f;
    if (overclockActive_) mult *= 2.0f;
    if (slot_) mult *= (1.0f + 0.08f * static_cast<float>(slot_->metaLevels[0]));
    r.xp += std::max(1, static_cast<int>(std::lround(static_cast<float>(rawXp) * mult)));
}

void GameState::addCoins(int rawCoins) {
    if (rawCoins <= 0) return;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    float mult = mut.coinMult * starter.coinYieldMult;
    if (slot_) mult *= (1.0f + 0.08f * static_cast<float>(slot_->metaLevels[1]));
    r.coins += std::max(1, static_cast<int>(std::lround(static_cast<float>(rawCoins) * mult)));
    if (slot_ && r.coins > slot_->maxCoinsHeld) {
        const int32_t prev = slot_->maxCoinsHeld;
        slot_->maxCoinsHeld = r.coins;
        if ((prev < 250 && r.coins >= 250) || (prev < 450 && r.coins >= 450)) {
            checkChallengesAndPersist();
        }
    }
}

cfg::TuningConfig GameState::effectiveTuning(const cfg::TuningConfig& base, const PinballWorld& world) const {
    const ActiveRunSave& r = run();
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));

    cfg::TuningConfig t = base;
    t.gravityMps2 = base.gravityMps2 * mut.gravityScale * starter.gravityScale * world.table().baseGravityScale;
    t.bumperImpulseNs = base.bumperImpulseNs * mut.bumperImpulseScale;
    t.ballRestitution = std::max(0.20f, std::min(0.85f, base.ballRestitution + starter.restitutionDelta));
    t.ballFriction = base.ballFriction * starter.frictionScale;
    if (phase() == RunPhase::BossBattle) {
        t.ballSaveSec = 3.0f;
    } else if (slot_) {
        t.ballSaveSec = base.ballSaveSec + 1.5f * static_cast<float>(slot_->metaLevels[2]);
    }
    if (overclockActive_) {
        t.ballMaxSpeedMps = base.ballMaxSpeedMps * 1.40f;
        t.bumperImpulseNs *= 1.15f;
    }
    if (voltTimer_ > 0.0f) {
        t.gravityMps2 = -28.0f;
    } else if (magnetTimer_ > 0.0f) {
        const BallSnapshot* primary = findPlayfieldBall(world);
        const float py = primary ? primary->yPx : 122.0f;
        t.ballLinearDamping = std::max(base.ballLinearDamping, 2.4f);
        t.gravityMps2 = (py > 134.0f) ? -18.0f : ((py < 110.0f) ? 10.0f : 0.0f);
    }
    return t;
}

void GameState::applyPhysicsModifiers(PinballWorld& world, const cfg::TuningConfig& baseTuning,
                                      const BossSystem& boss) {
    const ActiveRunSave& r = run();
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const SynergyCounts syn = synergies();

    world.applyTuning(effectiveTuning(baseTuning, world));

    float flipScale = hasRelicOp(data::EffectOp::GlassFlippersCrit) ? 0.75f : 1.0f;
    if (phase() == RunPhase::BossBattle) flipScale *= boss.flipperSpeedScale();
    world.setFlipperSpeedScale(flipScale);

    float decayScale = (2.6f / 3.2f) * starter.comboWindowScale * ((syn.volt >= 2) ? 1.54f : 1.0f);
    world.setComboDecayScale(decayScale);

    float densityScale = starter.densityScale * (hasRelicOp(data::EffectOp::LeadCoreHeavy) ? 1.35f : 1.0f);
    world.setBallDensityScale(densityScale);
}

void GameState::stepMountedSockets(float dtSec, PinballWorld& world, BossSystem& boss,
                                   BossStepResult& bossAccum, EventBus& bus) {
    const ActiveRunSave& r = run();
    const auto& table = world.table();
    for (int s = 0; s < cfg::kMaxSockets && s < table.socketCount; ++s) {
        socketCooldowns_[s] = std::max(0.0f, socketCooldowns_[s] - dtSec);
        socketFlash_[s] = std::max(0.0f, socketFlash_[s] - dtSec);
        const auto pk = static_cast<data::TablePieceKind>(r.socketPieces[s]);
        if (pk == data::TablePieceKind::None || socketCooldowns_[s] > 0.0f) continue;

        const float sx = table.sockets[s].x;
        const float sy = table.sockets[s].y;
        const float range = (pk == data::TablePieceKind::GravWell) ? 24.0f : 15.0f;
        for (int b = 0; b < world.maxBalls(); ++b) {
            const BallSnapshot& ball = world.ball(b);
            if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
            if (std::hypot(ball.xPx - sx, ball.yPx - sy) > range) continue;

            socketFlash_[s] = 0.25f;
            if (pk == data::TablePieceKind::TeslaCoil) {
                socketCooldowns_[s] = 0.70f;
                addXp(8);
                bus.push({EventType::SpinnerTick, sx, sy, 1.0f, 1, 2});
                if (phase() == RunPhase::BossBattle && boss.isActive()) {
                    bossAccum.bossDamageDealt += boss.dealExternalDamage(18, sx, sy, 0x1u, bus);
                }
            } else if (pk == data::TablePieceKind::RailBooster) {
                socketCooldowns_[s] = 0.65f;
                const float spd = std::hypot(ball.vxPx, ball.vyPx);
                const float nx = (spd > 10.0f) ? (ball.vxPx / spd) : 0.0f;
                const float ny = (spd > 10.0f) ? (ball.vyPx / spd) : -1.0f;
                world.boostBallVelocity(b, nx, ny, 1.5f, 0.95f);
                addXp(5);
                bus.push({EventType::UiClick, sx, sy, 0.9f, s, 3});
            } else if (pk == data::TablePieceKind::ChainSpinner) {
                socketCooldowns_[s] = 0.65f;
                world.addCombo(1, 2.6f);
                addXp(6);
                addCoins(3);
                addChargeAll(0.04f);
                bus.push({EventType::SpinnerTick, sx, sy, 1.0f, 1, 0});
            } else if (pk == data::TablePieceKind::Sawblade) {
                socketCooldowns_[s] = 0.55f;
                addXp(10);
                bus.push({EventType::BarrierHit, sx, sy, 0.95f, s, 0});
                if (phase() == RunPhase::BossBattle && boss.isActive()) {
                    const int spdBonus = static_cast<int>(std::hypot(ball.vxPx, ball.vyPx) * 0.03f);
                    bossAccum.bossDamageDealt += boss.dealExternalDamage(20 + spdBonus, sx, sy, 0x2u, bus);
                    boss.shockNearestMinion(12, sx, sy, bus, bossAccum);
                }
            } else if (pk == data::TablePieceKind::GravWell) {
                socketCooldowns_[s] = 0.45f;
                const float dx = table.centerlineX - ball.xPx;
                const float dy = -28.0f;
                const float len = std::max(1.0f, std::hypot(dx, dy));
                world.boostBallVelocity(b, dx / len, dy / len, 2.2f, 0.95f);
                addXp(4);
                bus.push({EventType::UiClick, sx, sy, 0.85f, s, 3});
            } else if (pk == data::TablePieceKind::CoinMint) {
                socketCooldowns_[s] = 0.70f;
                addCoins(6);
                addXp(4);
                bus.push({EventType::UiClick, sx, sy, 0.85f, s, 2});
            }
            break;
        }
    }
}

void GameState::stepPlay(float dtSec, PinballWorld& world, BossSystem& boss,
                         const cfg::TuningConfig& baseTuning, EventBus& bus, Rng& rng) {
    if (!isPlayablePhase()) return;

    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    voltTimer_ = std::max(0.0f, voltTimer_ - dtSec);
    magnetTimer_ = std::max(0.0f, magnetTimer_ - dtSec);
    if (skillChainTimer_ > 0.0f) {
        skillChainTimer_ = std::max(0.0f, skillChainTimer_ - dtSec);
        if (skillChainTimer_ == 0.0f) skillChainStage_ = 0;
    }

    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    if (starter.spawnsMiniCompanion && !twinCompanionSpawned_ && world.inPlayfieldBallCount() > 0 &&
        world.activeBallCount() < cfg::kMaxBalls) {
        twinCompanionSpawned_ = true;
        world.spawnPlayfieldBall(119.0f, 108.0f, 2.2f, 5.2f, BallType::Mini, false);
    }

    if (world.inPlayfieldBallCount() > 0) {
        if (starter.holdDrainCoinsPerSec > 0) {
            gildedHoldTimer_ += dtSec;
            if (gildedHoldTimer_ >= 1.0f) {
                gildedHoldTimer_ -= 1.0f;
                addCoins(starter.holdDrainCoinsPerSec);
            }
        }
        if (hasRelicOp(data::EffectOp::DebtCollectorTax)) {
            debtTaxTimer_ += dtSec;
            if (debtTaxTimer_ >= 10.0f) {
                debtTaxTimer_ -= 10.0f;
                r.coins = std::max<int32_t>(0, r.coins - 5);
            }
        }
    }

    if (phase() == RunPhase::PrepBalls && world.inPlayfieldBallCount() > 0 && !world.isBallSaveRescuing()) {
        const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
        const int actIdx = std::max<int>(0, (static_cast<int>(r.floorNum) - 1) / 4);
        const float actMult = (1.0f + 0.10f * static_cast<float>(actIdx)) * (isHardMode() ? 1.25f : 1.0f);
        r.dread01 = std::min(1.0f, r.dread01 + (dtSec / 75.0f) * mut.dreadRateMult * actMult);
        if (r.dread01 >= 1.0f) {
            world.setKickbackArmed(false);
            enterBossBattle(world, boss, true, bus);
            return;
        }
    }

    applyPhysicsModifiers(world, baseTuning, boss);

    BossStepResult bossAccum{};
    stepMountedSockets(dtSec, world, boss, bossAccum, bus);
    processPlayEvents(world, boss, bossAccum, bus, rng);

    if (phase() == RunPhase::BossBattle) {
        if (!boss.isPortalOpen()) bossFightSec_ += dtSec;
        const BossStepResult res = boss.update(dtSec, world, buildBossDamageModifiers(world), bus, rng);
        bossAccum.bossDamageDealt += res.bossDamageDealt;
        bossAccum.coinsEarned += res.coinsEarned;
        bossAccum.xpEarned += res.xpEarned;
        bossAccum.barriersBroken += res.barriersBroken;
        bossAccum.minionsKilled += res.minionsKilled;
        bossAccum.cardShardsEarned += res.cardShardsEarned;
        bossAccum.maxSingleHit = std::max(bossAccum.maxSingleHit, res.maxSingleHit);
        if (res.waveClearedNow) {
            setStatus("WAVE %d/%d: %s!", boss.wave(), boss.maxWaves(), boss.waveTitle());
        } else if (res.bossDefeatedNow || boss.isDefeated()) {
            setStatus("PORTAL OPEN! ENTER OR WAIT");
        }
        if (res.portalEntered) {
            r.runBossDamage += bossAccum.bossDamageDealt;
            r.runMinionsKilled += bossAccum.minionsKilled;
            if (slot_) {
                slot_->barriersBroken += bossAccum.barriersBroken;
                slot_->totalMinionsKilled += bossAccum.minionsKilled;
                slot_->bestSingleHit = std::max<int32_t>(slot_->bestSingleHit, bossAccum.maxSingleHit);
            }
            if (bossAccum.coinsEarned > 0) addCoins(bossAccum.coinsEarned);
            completeBossVictory(boss, bus, rng);
            return;
        }
    }

    if (bossAccum.bossDamageDealt > 0 || bossAccum.coinsEarned > 0 || bossAccum.xpEarned > 0 ||
        bossAccum.barriersBroken > 0 || bossAccum.minionsKilled > 0 || bossAccum.cardShardsEarned > 0) {
        r.runBossDamage += bossAccum.bossDamageDealt;
        r.runMinionsKilled += bossAccum.minionsKilled;
        if (slot_) {
            slot_->barriersBroken += bossAccum.barriersBroken;
            slot_->totalMinionsKilled += bossAccum.minionsKilled;
            slot_->bestSingleHit = std::max<int32_t>(slot_->bestSingleHit, bossAccum.maxSingleHit);
            if (bossAccum.barriersBroken > 0 || bossAccum.minionsKilled > 0 || bossAccum.maxSingleHit >= 85) {
                checkChallengesAndPersist();
            }
        }
        if (bossAccum.xpEarned > 0) addXp(bossAccum.xpEarned);
        if (bossAccum.coinsEarned > 0) addCoins(bossAccum.coinsEarned);
        if (bossAccum.cardShardsEarned > 0) {
            cardShards_ += bossAccum.cardShardsEarned;
            while (cardShards_ >= 3) grantCardShardReward(bus, rng);
        }
    }

    if (world.activeBallCount() == 0 && !world.isBallSaveRescuing()) {
        tickDurations(data::ItemDuration::OneBall);
        overclockActive_ = false;
        twinCompanionSpawned_ = false;
        if (phase() == RunPhase::PrepBalls) {
            r.prepBallsLeft = std::max<int32_t>(0, r.prepBallsLeft - 1);
            if (r.prepBallsLeft > 0) {
                r.phase = static_cast<uint8_t>(RunPhase::LevelUpDraft);
                rollOffers(false, false, rng);
                setStatus("LEVEL UP DRAFT! (%d LEFT)", static_cast<int>(r.prepBallsLeft));
                snapshotLaunchCheckpoint();
            } else {
                enterBossBattle(world, boss, false, bus);
            }
        } else if (phase() == RunPhase::BossBattle && !boss.isPortalOpen()) {
            r.bossHullHearts = std::max<int32_t>(0, r.bossHullHearts - 1);
            r.runBossFlawless = 0;
            bus.push({EventType::BallDrained, 119.0f, 300.0f, 1.4f,
                      static_cast<int>(r.bossHullHearts), 1});
            if (r.bossHullHearts > 0) {
                world.spawnBallInShooter(primaryBallType());
                setStatus("HULL BREACHED! %d/3 LEFT", static_cast<int>(r.bossHullHearts));
                snapshotLaunchCheckpoint();
            } else {
                boss.reset();
                handleRunDefeat();
            }
        }
    }
}

} // namespace core
