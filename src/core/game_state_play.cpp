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

}

RunChallengeSnapshot GameState::buildChallengeSnapshot() const {
    const ActiveRunSave& r = run();
    RunChallengeSnapshot snap{};
    snap.runMultiballs = r.runMultiballs;
    snap.runSacrifices = r.runDivesUsed;
    snap.runCursedRelics = countCursedItems(r);
    snap.runSynergyTier4 = r.runSynergyTier4Hit;
    snap.runNoCardActCleared = r.runActNoCardCleared;
    snap.runHardBossWith3Curses = runHardBossWith3Curses_;
    return snap;
}

void GameState::checkChallengesAndPersist() {
    if (!slot_ || freePlayActive_) return;
    if (evaluateChallenges(*slot_, buildChallengeSnapshot(), toasts_)) {
        saveDirty_ = true;
    }
}

void GameState::addChargeAll(float delta, const PinballWorld& world) {
    if (delta <= 0.0f) return;
    const int count = std::min<int>(run().handCardCount, data::kMaxHandCards);
    if (count <= 0) { cardPowerBonus01_ = 0.0f; return; }
    const RunComputedStats st = computeStats(world);
    cardPowerBonus01_ = std::min(1.0f, cardPowerBonus01_ + delta * 0.25f * st.chargeRateMult);
    for (int i = 0; i < count; ++i) handCharge01_[i] = 1.0f;
}

void GameState::addXp(int rawXp, const PinballWorld& world) {
    if (rawXp <= 0) return;
    ActiveRunSave& r = mutRun();
    const float comboXp = 1.0f + 0.04f * static_cast<float>(std::min(15, std::max(0, world.comboCount())));
    float mult = computeStats(world).xpMult * comboXp;
    if (phase() == RunPhase::PrepBalls && r.dread01 >= 0.50f) mult *= 0.70f;
    if (overclockActive_) mult *= 2.0f;
    r.xp += std::max(1, static_cast<int>(std::lround(static_cast<float>(rawXp) * mult)));
}

void GameState::addCoins(int rawCoins, const PinballWorld& world) {
    if (rawCoins <= 0) return;
    ActiveRunSave& r = mutRun();
    const float mult = computeStats(world).coinMult;
    r.coins += std::max(1, static_cast<int>(std::lround(static_cast<float>(rawCoins) * mult)));
    if (slot_ && !freePlayActive_ && r.coins > slot_->maxCoinsHeld) {
        const int32_t prev = slot_->maxCoinsHeld;
        slot_->maxCoinsHeld = r.coins;
        if ((prev < 250 && r.coins >= 250) || (prev < 400 && r.coins >= 400) ||
            (prev < 650 && r.coins >= 650)) {
            checkChallengesAndPersist();
        }
    }
}

cfg::TuningConfig GameState::effectiveTuning(const cfg::TuningConfig& base, const PinballWorld& world) const {
    const ActiveRunSave& r = run();
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const RunComputedStats st = computeStats(world);

    cfg::TuningConfig t = base;
    t.gravityMps2 = base.gravityMps2 * mut.gravityScale * starter.gravityScale *
                    world.table().baseGravityScale * st.gravityScale * gamblerGravMult_;
    if (floatTimer_ > 0.0f) t.gravityMps2 *= 0.55f;
    t.bumperImpulseNs = base.bumperImpulseNs * mut.bumperImpulseScale;
    t.ballRestitution = std::max(0.20f, std::min(0.85f, base.ballRestitution + starter.restitutionDelta));
    t.ballFriction = base.ballFriction * starter.frictionScale;
    t.ballMaxSpeedMps = base.ballMaxSpeedMps * st.ballSpeedScale;
    if (phase() == RunPhase::BossBattle) {
        t.ballSaveSec = 3.0f;
    } else if (slot_) {
        t.ballSaveSec = base.ballSaveSec + 1.5f * static_cast<float>(slot_->metaLevels[2]);
    }
    if (overclockActive_) {
        t.ballMaxSpeedMps *= 1.40f;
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
    const RunComputedStats st = computeStats(world);

    world.applyTuning(effectiveTuning(baseTuning, world));

    float flipScale = st.flipperPowerScale;
    if (phase() == RunPhase::BossBattle && boss.hasActiveBossHull()) flipScale *= boss.flipperSpeedScale();
    world.setFlipperSpeedScale(flipScale);

    world.setComboDecayScale((2.6f / 3.2f) * st.comboWindowMult);

    bool heavy = false;
    for (int i = 0; i < r.relicCount; ++i) {
        if (const auto* d = data::findItemById(r.relicIds[i])) {
            if (d->op == data::EffectOp::LeadCoreHeavy) { heavy = true; break; }
        }
    }
    world.setBallDensityScale(starter.densityScale * (heavy ? 1.35f : 1.0f));
    const int kbMax = std::min(3, 1 + shopKickbackLevel() + st.bonusKickbackLevels);
    world.setMaxKickbackCharges(kbMax);
}

void GameState::stepMountedSockets(float dtSec, PinballWorld& world, BossSystem& boss,
                                   BossStepResult& bossAccum, EventBus& bus, Rng& rng) {
    const ActiveRunSave& r = run();
    const auto& table = world.table();
    const RunComputedStats st = computeStats(world);
    ItemActionContext ctx = makeActionCtx(world, boss, bossAccum, bus, rng, st);

    for (int s = 0; s < cfg::kMaxSockets && s < table.socketCount; ++s) {
        socketCooldowns_[s] = std::max(0.0f, socketCooldowns_[s] - dtSec);
        socketFlash_[s] = std::max(0.0f, socketFlash_[s] - dtSec);
        const auto pk = static_cast<data::TablePieceKind>(r.socketPieces[s]);
        if (pk == data::TablePieceKind::None) continue;

        const float sx = table.sockets[s].x, sy = table.sockets[s].y;
        if (pk == data::TablePieceKind::GravWell) {
            for (int b = 0; b < world.maxBalls(); ++b) {
                const BallSnapshot& ball = world.ball(b);
                if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
                const float dx = sx - ball.xPx, dy = sy - ball.yPx;
                const float dist = std::hypot(dx, dy);
                if (dist > 26.0f && dist < 74.0f) {
                    const float pull = (1.0f - (dist - 26.0f) / 48.0f) * 0.065f;
                    world.applyBallImpulse(b, (dx / dist) * pull, (dy / dist) * pull - 0.020f);
                }
            }
        }
        if (socketCooldowns_[s] > 0.0f) continue;
        const float range = (pk == data::TablePieceKind::GravWell || pk == data::TablePieceKind::Repulsor || pk == data::TablePieceKind::Singularity) ? 26.0f : 19.0f;
        for (int b = 0; b < world.maxBalls(); ++b) {
            const BallSnapshot& ball = world.ball(b);
            if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
            if (std::hypot(ball.xPx - sx, ball.yPx - sy) > range) continue;
            triggerSocketPiece(s, pk, b, true, ctx);
            break;
        }
    }
    stepAutoSockets(dtSec, ctx);
}

void GameState::clearPrepDrones() {
    for (int i = 0; i < kMaxPrepDrones; ++i) prepDrones_[i] = PrepLootDrone{};
    prepDroneSpawnTimer_ = 3.5f;
}

void GameState::stepPrepDrones(float dtSec, PinballWorld& world, BossSystem& boss,
                               BossStepResult& bossAccum, EventBus& bus, Rng& rng) {
    (void)boss;
    if (phase() != RunPhase::PrepBalls || freePlayActive_ || isInBonusRoom()) {
        clearPrepDrones();
        return;
    }

    const auto& table = world.table();
    const float minX = 46.0f;
    const float maxX = 192.0f;
    const float minY = 104.0f;
    const float maxY = std::max(minY + 36.0f, std::min(224.0f, table.funnelTopYPx - 108.0f));
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(run().starterBallId));

    int activeCount = 0;
    for (int i = 0; i < kMaxPrepDrones; ++i) {
        if (prepDrones_[i].active) ++activeCount;
    }

    if (world.inPlayfieldBallCount() > 0 && activeCount < kMaxPrepDrones) {
        prepDroneSpawnTimer_ -= dtSec;
        if (prepDroneSpawnTimer_ <= 0.0f) {
            for (int i = 0; i < kMaxPrepDrones; ++i) {
                if (prepDrones_[i].active) continue;
                PrepLootDrone& d = prepDrones_[i];
                const bool fromLeft = rng.chance(0.5f);
                d.active = true;
                d.kind = static_cast<uint8_t>(rng.rangeInt(0, 2));
                d.xPx = fromLeft ? (minX + 6.0f) : (maxX - 6.0f);
                d.yPx = rng.rangeFloat(minY + 10.0f, maxY - 10.0f);
                const float spd = rng.rangeFloat(36.0f, 52.0f);
                d.vxPx = fromLeft ? spd : -spd;
                d.vyPx = rng.rangeFloat(-14.0f, 14.0f);
                d.radiusPx = 10.5f;
                d.spinRad = 0.0f;
                d.lifeSec = 14.0f;
                bus.push({EventType::UiClick, d.xPx, d.yPx, 0.72f, 0, 10});
                break;
            }
            prepDroneSpawnTimer_ = rng.rangeFloat(7.5f, 10.5f);
        }
    }

    for (int i = 0; i < kMaxPrepDrones; ++i) {
        PrepLootDrone& d = prepDrones_[i];
        if (!d.active) continue;
        d.lifeSec -= dtSec;
        if (d.lifeSec <= 0.0f) {
            d.active = false;
            continue;
        }
        d.xPx += d.vxPx * dtSec;
        d.yPx += d.vyPx * dtSec;
        if (d.xPx < minX) { d.xPx = minX; d.vxPx = std::fabs(d.vxPx); }
        else if (d.xPx > maxX) { d.xPx = maxX; d.vxPx = -std::fabs(d.vxPx); }
        if (d.yPx < minY) { d.yPx = minY; d.vyPx = std::fabs(d.vyPx); }
        else if (d.yPx > maxY) { d.yPx = maxY; d.vyPx = -std::fabs(d.vyPx); }
        d.spinRad += ((d.kind == 1u) ? -5.0f : 4.2f) * dtSec;

        for (int b = 0; b < world.maxBalls(); ++b) {
            const BallSnapshot& ball = world.ball(b);
            if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
            const float dx = ball.xPx - d.xPx;
            const float dy = ball.yPx - d.yPx;
            const float dist = std::hypot(dx, dy);
            if (dist > d.radiusPx + ball.radiusPx + 2.0f) continue;

            if (d.kind == 0u) {
                addCoins(3, world);
                addXp(6, world);
                setStatus("LOOT DRONE! +3C +6XP");
            } else if (d.kind == 1u) {
                if (run().handCardCount > 0) cardPowerBonus01_ = std::min(1.0f, cardPowerBonus01_ + 0.20f);
                addXp(8, world);
                setStatus("VOLT DRONE! +8XP +BOOST");
            } else {
                addXp(12, world);
                addCoins(1, world);
                setStatus("DATA DRONE! +12XP +1C");
            }

            world.addCombo(1, 3.2f);
            bossAccum.minionsKilled += 1;
            bus.push({EventType::MinionKilled, d.xPx, d.yPx, 1.1f, static_cast<int>(d.kind), d.kind});
            if (!starter.piercesMinions && dist > 0.5f) {
                world.applyBallImpulse(b, (dx / dist) * 0.06f, (dy / dist) * 0.06f);
            }
            d.active = false;
            break;
        }
    }
}

void GameState::enterBonusRoom(PinballWorld& world, EventBus& bus, Rng& rng) {
    secretPortalOpen_ = false;
    secretPortalTimer_ = 0.0f;
    bonusRoomTimer_ = kBonusRoomDurationSec;
    bonusCoinsEarned_ = 0;
    bonusXpEarned_ = 0;
    for (int i = 0; i < kMaxBonusTargets; ++i) bonusTargets_[i] = BonusTarget{};
    for (int i = 0; i < cfg::kMaxBalls; ++i) bonusHitCd_[i] = 0.0f;
    clearPrepDrones();

    bonusRoomKind_ = rng.chance(0.5f) ? BonusRoomKind::CoinRush : BonusRoomKind::ShadowMiniBoss;
    world.setBossArenaActive(true, &bus);
    world.addBallSaveTime(15.5f);

    if (bonusRoomKind_ == BonusRoomKind::CoinRush) {
        static constexpr float kArcX[kMaxBonusTargets] = { 58.0f, 80.0f, 106.0f, 132.0f, 158.0f, 180.0f };
        static constexpr float kArcY[kMaxBonusTargets] = { 174.0f, 136.0f, 114.0f, 114.0f, 136.0f, 174.0f };
        for (int i = 0; i < kMaxBonusTargets; ++i) {
            bonusTargets_[i] = { true, kArcX[i], kArcY[i], 0.0f, 11.0f, 1, 1 };
        }
        setStatus("BONUS: COIN RUSH! (15S)");
    } else {
        const float dirVx = rng.chance(0.5f) ? 68.0f : -68.0f;
        bonusTargets_[0] = { true, 119.0f, 132.0f, dirVx, 15.0f, 5, 5 };
        setStatus("BONUS: SHADOW MINI-BOSS!");
    }
    bus.push({EventType::PortalEntered, kSecretPortalXPx, secretPortalYPx_, 1.35f, 0, 5});
}

void GameState::exitBonusRoom(PinballWorld& world, EventBus& bus, bool completedEarly) {
    const int coins = bonusCoinsEarned_;
    const int xp = bonusXpEarned_;
    bonusRoomKind_ = BonusRoomKind::None;
    bonusRoomTimer_ = 0.0f;
    for (int i = 0; i < kMaxBonusTargets; ++i) bonusTargets_[i] = BonusTarget{};
    for (int i = 0; i < cfg::kMaxBalls; ++i) bonusHitCd_[i] = 0.0f;
    world.setBossArenaActive(false);
    world.addBallSaveTime(4.0f);
    setStatus(completedEarly ? "PERFECT! +%dC +%dXP +SHD" : "BONUS END! +%dC +%dXP", coins, xp);
    if (!completedEarly) {
        bus.push({EventType::PortalEntered, kSecretPortalXPx, secretPortalYPx_, 1.0f, 0, 6});
    }
}

void GameState::stepSecretPortalAndBonusRoom(float dtSec, PinballWorld& world, EventBus& bus, Rng& rng) {
    for (int i = 0; i < cfg::kMaxBalls; ++i) {
        bonusHitCd_[i] = std::max(0.0f, bonusHitCd_[i] - dtSec);
    }

    if (phase() != RunPhase::PrepBalls) {
        if (isInBonusRoom()) exitBonusRoom(world, bus, false);
        else { secretPortalOpen_ = false; secretPortalTimer_ = 0.0f; }
        return;
    }

    if (isInBonusRoom() && world.ballSaveTimer() < 4.0f) {
        world.addBallSaveTime(4.0f);
    }

    if (secretPortalOpen_ && !isInBonusRoom()) {
        secretPortalTimer_ = std::max(0.0f, secretPortalTimer_ - dtSec);
        if (secretPortalTimer_ <= 0.0f) {
            secretPortalOpen_ = false;
            setStatus("SECRET PORTAL CLOSED");
            return;
        }
        for (int b = 0; b < world.maxBalls(); ++b) {
            const BallSnapshot& ball = world.ball(b);
            if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
            if (std::hypot(ball.xPx - kSecretPortalXPx, ball.yPx - secretPortalYPx_) <= 16.0f + ball.radiusPx) {
                enterBonusRoom(world, bus, rng);
                return;
            }
        }
        return;
    }

    if (!isInBonusRoom()) return;

    bonusRoomTimer_ = std::max(0.0f, bonusRoomTimer_ - dtSec);
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(run().starterBallId));
    const int vMult = (starter.gimmick == data::BallGimmick::VoidwalkerPortalMaster) ? 2 : 1;
    auto awardBonusCoins = [&](int raw) {
        const int32_t before = mutRun().coins;
        addCoins(raw * vMult, world);
        bonusCoinsEarned_ += static_cast<int>(mutRun().coins - before);
    };
    auto awardBonusXp = [&](int raw) {
        const int32_t before = mutRun().xp;
        addXp(raw * vMult, world);
        bonusXpEarned_ += static_cast<int>(mutRun().xp - before);
    };

    if (bonusRoomKind_ == BonusRoomKind::CoinRush) {
        int remaining = 0;
        for (int t = 0; t < kMaxBonusTargets; ++t) {
            BonusTarget& tgt = bonusTargets_[t];
            if (!tgt.active) continue;
            bool hit = false;
            for (int b = 0; b < world.maxBalls(); ++b) {
                const BallSnapshot& ball = world.ball(b);
                if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
                if (std::hypot(ball.xPx - tgt.xPx, ball.yPx - tgt.yPx) <= tgt.radiusPx + ball.radiusPx + 2.0f) {
                    tgt.active = false;
                    awardBonusCoins(3);
                    awardBonusXp(5);
                    world.addCombo(1, 3.2f);
                    bus.push({EventType::BumperHit, tgt.xPx, tgt.yPx, 1.0f, world.comboCount(), 1});
                    bus.push({EventType::MinionKilled, tgt.xPx, tgt.yPx, 1.0f, 0, 0});
                    hit = true;
                    break;
                }
            }
            if (!hit && tgt.active) ++remaining;
        }
        if (remaining == 0) {
            awardBonusCoins(8);
            cardPowerBonus01_ = std::min(1.0f, cardPowerBonus01_ + 0.25f);
            cardShards_ += 1;
            if (cardShards_ >= 3) grantCardShardReward(bus, rng);
            bus.push({EventType::CardCast, 119.0f, 130.0f, 1.25f, 15, 5});
            exitBonusRoom(world, bus, true);
            return;
        }
    } else if (bonusRoomKind_ == BonusRoomKind::ShadowMiniBoss) {
        BonusTarget& tgt = bonusTargets_[0];
        if (tgt.active) {
            tgt.xPx += tgt.vxPx * dtSec;
            if (tgt.xPx <= 52.0f) { tgt.xPx = 52.0f; tgt.vxPx = std::fabs(tgt.vxPx); }
            else if (tgt.xPx >= 186.0f) { tgt.xPx = 186.0f; tgt.vxPx = -std::fabs(tgt.vxPx); }

            for (int b = 0; b < world.maxBalls(); ++b) {
                const BallSnapshot& ball = world.ball(b);
                if (!ball.active || !ball.inPlayfield || ball.captured || ball.onRail || ball.rescuing) continue;
                if (bonusHitCd_[b] > 0.0f) continue;
                const float dx = ball.xPx - tgt.xPx;
                const float dy = ball.yPx - tgt.yPx;
                const float dist = std::hypot(dx, dy);
                if (dist > tgt.radiusPx + ball.radiusPx) continue;

                bonusHitCd_[b] = 0.22f;
                const float safeDist = std::max(1.0f, dist);
                world.applyBallImpulse(b, (dx / safeDist) * 1.8f, (dy / safeDist) * 1.8f);
                tgt.hp -= 1;
                awardBonusCoins(2);
                awardBonusXp(5);
                bus.push({EventType::BossDamaged, tgt.xPx, tgt.yPx, 1.05f, 25,
                          static_cast<uint8_t>(static_cast<uint8_t>(ball.type) & 0x3u)});
                if (tgt.hp <= 0) {
                    tgt.active = false;
                    awardBonusCoins(10);
                    awardBonusXp(15);
                    cardPowerBonus01_ = std::min(1.0f, cardPowerBonus01_ + 0.25f);
                    cardShards_ += 1;
                    if (cardShards_ >= 3) grantCardShardReward(bus, rng);
                    bus.push({EventType::BarrierShattered, tgt.xPx, tgt.yPx, 1.3f, 0, 13});
                    exitBonusRoom(world, bus, true);
                    return;
                }
                break;
            }
        }
    }

    if (bonusRoomTimer_ <= 0.0f) {
        exitBonusRoom(world, bus, false);
    }
}

void GameState::stepPlay(float dtSec, PinballWorld& world, BossSystem& boss,
                         const cfg::TuningConfig& baseTuning, EventBus& bus, Rng& rng) {
    if (!isPlayablePhase()) return;
    if (freePlayActive_) {
        world.applyTuning(effectiveTuning(baseTuning, world));
        stepFreePlay(world, bus, rng);
        return;
    }

    ActiveRunSave& r = mutRun();
    voltTimer_ = std::max(0.0f, voltTimer_ - dtSec);
    magnetTimer_ = std::max(0.0f, magnetTimer_ - dtSec);
    bulletTimeTimer_ = std::max(0.0f, bulletTimeTimer_ - dtSec);
    floatTimer_ = std::max(0.0f, floatTimer_ - dtSec);
    cardCastCooldown_ = std::max(0.0f, cardCastCooldown_ - dtSec);
    arenaBannerTimer_ = std::max(0.0f, arenaBannerTimer_ - dtSec);
    plasmaAoeCd_ = std::max(0.0f, plasmaAoeCd_ - dtSec);
    flipProcCd_ = std::max(0.0f, flipProcCd_ - dtSec);
    bossHitProcCd_ = std::max(0.0f, bossHitProcCd_ - dtSec);
    if (skillChainTimer_ > 0.0f) {
        skillChainTimer_ = std::max(0.0f, skillChainTimer_ - dtSec);
        if (skillChainTimer_ == 0.0f) skillChainStage_ = 0;
    }

    const int curPlayBalls = world.inPlayfieldBallCount();
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    if (curPlayBalls > prevInPlayfieldBalls_) {
        antimatterPhaseReady_ = true;
        if (starter.gimmick == data::BallGimmick::GamblerLaunchRoll) {
            gamblerGravMult_ = rng.rangeFloat(0.88f, 1.12f);
            gamblerDmgMult_ = rng.rangeFloat(0.90f, 1.35f);
            gamblerCoinMult_ = rng.rangeFloat(0.95f, 1.40f);
            setStatus("GAMBLER ROLL: %.2FX DMG!", gamblerDmgMult_);
        }
    }
    prevInPlayfieldBalls_ = curPlayBalls;

    if (starter.spawnsMiniCompanion && !twinCompanionSpawned_ && curPlayBalls > 0 &&
        world.activeBallCount() < cfg::kMaxBalls) {
        twinCompanionSpawned_ = true;
        world.spawnPlayfieldBall(119.0f, 108.0f, 2.2f, 5.2f, BallType::Mini, false);
    }

    if (curPlayBalls > 0) {
        const float upfieldY = world.table().funnelTopYPx - 78.0f;
        bool upfieldActive = false;
        for (int i = 0; i < world.maxBalls(); ++i) {
            const BallSnapshot& b = world.ball(i);
            if (!b.active || !b.inPlayfield) continue;
            if (b.captured || b.onRail || b.rescuing || b.yPx < upfieldY) {
                upfieldActive = true;
                break;
            }
        }
        if (upfieldActive) {
            prepActivityTimer_ = 4.0f;
            prepStallWarned_ = false;
        } else {
            prepActivityTimer_ = std::max(0.0f, prepActivityTimer_ - dtSec);
        }
    } else {
        prepActivityTimer_ = 4.0f;
        prepStallWarned_ = false;
    }

    if (curPlayBalls > 0) {
        if (starter.holdDrainCoinsPerSec > 0 && prepActivityTimer_ > 0.0f) {
            gildedHoldTimer_ += dtSec;
            if (gildedHoldTimer_ >= 4.0f) { gildedHoldTimer_ -= 4.0f; addCoins(starter.holdDrainCoinsPerSec, world); }
        }
        bool hasDebt = false;
        for (int i = 0; i < r.relicCount; ++i) {
            if (const auto* d = data::findItemById(r.relicIds[i])) {
                if (d->op == data::EffectOp::DebtCollectorTax) { hasDebt = true; break; }
            }
        }
        if (hasDebt) {
            debtTaxTimer_ += dtSec;
            if (debtTaxTimer_ >= 10.0f) { debtTaxTimer_ -= 10.0f; r.coins = std::max<int32_t>(0, r.coins - 4); }
        }
    }

    const RunComputedStats st = computeStats(world);
    if (phase() == RunPhase::PrepBalls && !isInBonusRoom() && curPlayBalls > 0 && !world.isBallSaveRescuing()) {
        if (prepActivityTimer_ > 0.0f) {
            const int actIdx = std::max<int>(0, (static_cast<int>(r.floorNum) - 1) / 4);
            const float actMult = (1.0f + 0.10f * static_cast<float>(actIdx)) * (isHardMode() ? 1.25f : 1.0f);
            const float dreadPerSec = (1.0f / 75.0f) * st.dreadRateMult * actMult;
            r.dread01 = std::min(1.0f, r.dread01 + dtSec * dreadPerSec);
            const float secToMax = (dreadPerSec > 0.0001f) ? ((1.0f - r.dread01) / dreadPerSec) : 99.0f;
            if (!dreadCriticalWarned_ && secToMax <= 5.0f && r.dread01 < 1.0f) {
                dreadCriticalWarned_ = true;
                setStatus("5S TO BOSS! SURVIVE FOR BONUS!");
                bus.push({EventType::NudgeWarn, 119.0f, 160.0f, 1.2f, 0, 14});
            }
            if (r.dread01 >= 1.0f) {
                enterPreBossDraftOrBattle(world, boss, true, bus, rng);
                return;
            }
        } else if (!prepStallWarned_) {
            prepStallWarned_ = true;
            setStatus("STALL! SHOOT UPFIELD");
        }
    }

    applyPhysicsModifiers(world, baseTuning, boss);

    BossStepResult bossAccum{};
    stepMountedSockets(dtSec, world, boss, bossAccum, bus, rng);
    stepPrepDrones(dtSec, world, boss, bossAccum, bus, rng);
    ItemActionContext gCtx = makeActionCtx(world, boss, bossAccum, bus, rng, st);
    applyBallGimmickStep(dtSec, gCtx);
    processPlayEvents(world, boss, bossAccum, bus, rng);
    stepSecretPortalAndBonusRoom(dtSec, world, bus, rng);

    if (isNonBossEncounterActive()) {
        const auto kind = activeEncounterKind();
        if (kind == data::FloorEncounterKind::SurvivalGauntlet && curPlayBalls > 0) {
            if (prepActivityTimer_ > 0.0f) {
                encTimerSec_ = std::max(0.0f, encTimerSec_ - dtSec);
                r.dread01 = std::min(0.99f, 1.0f - encTimerSec_ / 45.0f);
            } else if (!prepStallWarned_) {
                prepStallWarned_ = true;
                setStatus("STALL! SHOOT UPFIELD");
            }
            encSpawnTimer_ -= dtSec; encMortarTimer_ -= dtSec;
            if (encSpawnTimer_ <= 0.0f) {
                encSpawnTimer_ = 6.5f;
                boss.spawnEncounterMinion(rng.chance(0.5f) ? 68.0f : 170.0f, 160.0f, rng.rangeFloat(-48.0f, 48.0f), 26.0f);
            }
            if (encMortarTimer_ <= 0.0f) {
                encMortarTimer_ = 5.0f;
                boss.spawnEncounterMortar(rng.rangeFloat(68.0f, 170.0f), 92.0f, rng.rangeFloat(-18.0f, 18.0f), 54.0f);
            }
            if (encTimerSec_ <= 0.0f) { completeEncounterVictory(world, boss, bus, rng); return; }
        } else if (kind == data::FloorEncounterKind::MinionSiege && curPlayBalls > 0) {
            encSpawnTimer_ -= dtSec;
            if (encSpawnTimer_ <= 0.0f) {
                encSpawnTimer_ = 2.8f;
                boss.spawnEncounterMinion(rng.rangeFloat(62.0f, 176.0f), 130.0f, rng.rangeFloat(-50.0f, 50.0f), 26.0f);
            }
        }
    }

    if (phase() == RunPhase::BossBattle && !isNonBossEncounterActive() && curPlayBalls > 0 && carryoverExtraBalls_ > 0) {
        const int nDeploy = carryoverExtraBalls_;
        carryoverExtraBalls_ = 0;
        for (int k = 0; k < nDeploy && world.activeBallCount() < cfg::kMaxBalls; ++k) {
            const float side = ((k & 1) == 0) ? -1.0f : 1.0f;
            world.spawnPlayfieldBall(119.0f + side * 14.0f, 102.0f, side * 2.5f, -4.4f, BallType::Mini, false);
        }
        setStatus("CARRYOVER MULTIBALL! +%d", nDeploy);
        bus.push({EventType::HoleEjected, 119.0f, 102.0f, 1.25f, 2, static_cast<uint8_t>(data::HoleKind::Multiball)});
    }

    if (phase() == RunPhase::BossBattle && boss.isActive()) {
        if (boss.hasActiveBossHull() && !boss.isPortalOpen()) {
            bossFightSec_ += dtSec;
            if (curPlayBalls > 0 && prepActivityTimer_ > 0.0f) {
                r.dread01 = std::min(1.0f, r.dread01 + dtSec * (1.0f / 50.0f) * st.dreadRateMult);
            }
        }
        const BossStepResult res = boss.update(dtSec * physicsTimeScale(), world, buildBossDamageModifiers(world), bus, rng);
        bossAccum.bossDamageDealt += res.bossDamageDealt;
        bossAccum.coinsEarned += res.coinsEarned;
        bossAccum.xpEarned += res.xpEarned;
        bossAccum.barriersBroken += res.barriersBroken;
        bossAccum.minionsKilled += res.minionsKilled;
        bossAccum.cardShardsEarned += res.cardShardsEarned;
        bossAccum.maxSingleHit = std::max(bossAccum.maxSingleHit, res.maxSingleHit);
        if (res.coinsDrained > 0) r.coins = std::max<int32_t>(0, r.coins - res.coinsDrained);
        if (res.extraCharge01 > 0.0f) addChargeAll(res.extraCharge01, world);
        if (res.phasedBarrierNow) { antimatterPhaseReady_ = false; setStatus("ANTIMATTER PHASED!"); }
        if (res.waveClearedNow) setStatus("WAVE %d/%d: %s!", boss.wave(), boss.maxWaves(), boss.waveTitle());
        else if (res.bossDefeatedNow || boss.isDefeated()) setStatus("PORTAL OPEN! ENTER OR WAIT");
        if (res.portalEntered) {
            r.runBossDamage += bossAccum.bossDamageDealt; r.runMinionsKilled += bossAccum.minionsKilled;
            if (slot_) {
                slot_->barriersBroken += bossAccum.barriersBroken;
                slot_->totalMinionsKilled += bossAccum.minionsKilled;
                slot_->bestSingleHit = std::max<int32_t>(slot_->bestSingleHit, bossAccum.maxSingleHit);
            }
            if (bossAccum.coinsEarned > 0) addCoins(bossAccum.coinsEarned, world);
            completeBossVictory(world, boss, bus, rng);
            return;
        }
    }

    if (bossAccum.barriersBroken > 0) fireRelicTriggers(data::TriggerKind::OnBarrierBreak, 119.0f, 180.0f, gCtx);
    if (bossAccum.minionsKilled > 0) {
        if (activeEncounterKind() == data::FloorEncounterKind::MinionSiege) encMinionsDone_ += bossAccum.minionsKilled;
        fireRelicTriggers(data::TriggerKind::OnMinionKill, 119.0f, 180.0f, gCtx);
    }
    if (bossAccum.bossDamageDealt > 0 && bossHitProcCd_ <= 0.0f) {
        bossHitProcCd_ = 0.50f;
        fireRelicTriggers(data::TriggerKind::OnBossHit, boss.xPx(), boss.yPx(), gCtx);
    }

    if (isNonBossEncounterActive()) {
        const auto kind = activeEncounterKind();
        if (kind == data::FloorEncounterKind::VaultHeist &&
            encRampsDone_ >= encRampsGoal_ && encDropsDone_ >= encDropsGoal_ && encBumpersDone_ >= encBumpersGoal_) {
            freeShopPickAvailable_ = true; addCoins(14 + r.floorNum, world);
            completeEncounterVictory(world, boss, bus, rng); return;
        }
        if (kind == data::FloorEncounterKind::MinionSiege && encMinionsDone_ >= encMinionsGoal_) {
            completeEncounterVictory(world, boss, bus, rng); return;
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
            if (bossAccum.barriersBroken > 0 || bossAccum.minionsKilled > 0 || bossAccum.maxSingleHit >= 100) {
                checkChallengesAndPersist();
            }
        }
        if (bossAccum.xpEarned > 0) addXp(bossAccum.xpEarned, world);
        if (bossAccum.coinsEarned > 0) addCoins(bossAccum.coinsEarned, world);
        if (bossAccum.cardShardsEarned > 0) {
            cardShards_ += bossAccum.cardShardsEarned;
            while (cardShards_ >= 3) grantCardShardReward(bus, rng);
        }
    }

    if (world.activeBallCount() == 0 && !world.isBallSaveRescuing()) {
        if (starter.gimmick == data::BallGimmick::PhantomFloorRescue && !phantomRescueUsedFloor_) {
            phantomRescueUsedFloor_ = true;
            world.spawnBallInShooter(primaryBallType());
            setStatus("PHANTOM RESCUE! (1/FLR)");
            bus.push({EventType::BallSaved, 119.0f, 300.0f, 1.1f, 0, 0});
            return;
        }
        tickDurations(data::ItemDuration::OneBall);
        overclockActive_ = false; twinCompanionSpawned_ = false;
        if (phase() == RunPhase::PrepBalls) {
            if (isInBonusRoom()) exitBonusRoom(world, bus, false);
            else if (secretPortalOpen_) clearBonusRoomState();
            r.prepBallsLeft = std::max<int32_t>(0, r.prepBallsLeft - 1);
            if (r.prepBallsLeft > 0) {
                r.phase = static_cast<uint8_t>(RunPhase::LevelUpDraft);
                rollOffers(false, false, rng);
                setStatus("LEVEL UP DRAFT! (%d LEFT)", static_cast<int>(r.prepBallsLeft));
                snapshotLaunchCheckpoint();
            } else enterPreBossDraftOrBattle(world, boss, false, bus, rng);
        } else if (phase() == RunPhase::BossBattle && !boss.isPortalOpen()) {
            r.bossHullHearts = std::max<int32_t>(0, r.bossHullHearts - 1);
            const bool isNonBossEnc = isNonBossEncounterActive();
            if (isNonBossEnc) r.prepBallsLeft = r.bossHullHearts;
            r.runBossFlawless = 0;
            bus.push({EventType::BallDrained, 119.0f, 300.0f, 1.4f, static_cast<int>(r.bossHullHearts), static_cast<uint8_t>(isNonBossEnc ? 2u : 1u)});
            if (r.bossHullHearts > 0) {
                world.spawnBallInShooter(primaryBallType());
                setStatus(isNonBossEnc ? "BALL LOST! %d LEFT" : "HULL BREACHED! %d LEFT",
                          static_cast<int>(r.bossHullHearts));
                snapshotLaunchCheckpoint();
            } else { boss.reset(); handleRunDefeat(); }
        }
    }
}

}
