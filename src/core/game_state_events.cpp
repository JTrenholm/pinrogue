#include "core/game_state.h"

#include <algorithm>
#include <cmath>

namespace core {
namespace {

const BallSnapshot* findPlayfieldBallEv(const PinballWorld& world) {
    const BallSnapshot* best = nullptr;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& b = world.ball(i);
        if (b.active && b.inPlayfield && !b.captured && (!best || b.yPx > best->yPx)) best = &b;
    }
    return best;
}

}

void GameState::processFreePlayEvents(PinballWorld& world, EventBus& bus) {
    const int evCount = bus.size();
    const int mult = std::min(5, 1 + std::max(0, world.comboCount()) / 3);
    for (int i = 0; i < evCount; ++i) {
        const GameEvent& e = bus[i];
        switch (e.type) {
            case EventType::BumperHit: {
                const int pts = 25 * mult;
                freePlayScore_ += pts;
                lastFreePlayBumperPts_ = pts;
                setStatus("BUMPER %dX! +%d", mult, pts);
                break;
            }
            case EventType::SlingshotHit:
                freePlayScore_ += 15 * mult;
                break;
            case EventType::SpinnerTick:
                freePlayScore_ += 10 * mult;
                break;
            case EventType::RampCleared:
                freePlayScore_ += 250 * mult;
                setStatus("RAMP! +%d", 250 * mult);
                break;
            case EventType::BarrierHit:
                freePlayScore_ += ((e.tag == 1) ? 60 : 40) * mult;
                break;
            case EventType::ComboStep:
                if (e.tag == 1) { freePlayScore_ += 400 * mult; setStatus("DROP BANK! +%d", 400 * mult); }
                else if (e.tag == 2) { freePlayScore_ += 300 * mult; setStatus("LANES! +%d", 300 * mult); }
                else if (e.tag == 3) {
                    freePlayScore_ += 450 * mult;
                    setStatus("JACKPOT LANES! +%d", 450 * mult);
                } else if (e.tag == 4) {
                    freePlayScore_ += 350 * mult;
                    setStatus("SURGE LANES! +%d", 350 * mult);
                }
                break;
            case EventType::HoleCaptured: {
                const auto hk = static_cast<data::HoleKind>(e.tag);
                if (hk == data::HoleKind::Secret) {
                    freePlayScore_ += 600 * mult;
                    setStatus("VAULT! +%d", 600 * mult);
                } else if (hk == data::HoleKind::Multiball) {
                    freePlayScore_ += 250 * mult;
                    setStatus("BALL LOCK! +%d", 250 * mult);
                } else if (hk == data::HoleKind::Overcharge) {
                    freePlayScore_ += 400 * mult;
                    world.addCombo(2, 4.5f);
                    setStatus("OVERCHARGE! +%d", 400 * mult);
                } else if (hk == data::HoleKind::Bounty) {
                    freePlayScore_ += 500 * mult;
                    world.addCombo(1, 4.0f);
                    setStatus("BOUNTY! +%d", 500 * mult);
                } else if (hk == data::HoleKind::Warp) {
                    freePlayScore_ += 450 * mult;
                    world.addBallSaveTime(3.0f);
                    if (!world.isKickbackArmed()) world.setKickbackArmed(true);
                    setStatus("WARP SURGE! +%d", 450 * mult);
                } else {
                    freePlayScore_ += 300 * mult;
                    setStatus("LOOT ALCOVE! +%d", 300 * mult);
                }
                break;
            }
            case EventType::HoleEjected:
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Multiball) && e.valueInt == 2) {
                    freePlayScore_ += 1000;
                    setStatus("MULTIBALL! +1000");
                }
                break;
            case EventType::TiltTriggered:
                setStatus("TILT! FLIPPERS LOCKED");
                break;
            default: break;
        }
    }
}

void GameState::processPlayEvents(PinballWorld& world, BossSystem& boss,
                                  BossStepResult& bossAccum, EventBus& bus, Rng& rng) {
    if (freePlayActive_) { processFreePlayEvents(world, bus); return; }

    ActiveRunSave& r = mutRun();
    const SynergyCounts syn = synergies();
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const int teslaCount = [&]() {
        int c = 0;
        for (int s = 0; s < cfg::kMaxSockets; ++s) {
            if (static_cast<data::TablePieceKind>(r.socketPieces[s]) == data::TablePieceKind::TeslaCoil) ++c;
        }
        return c;
    }();
    const RunComputedStats st = computeStats(world);
    ItemActionContext ctx = makeActionCtx(world, boss, bossAccum, bus, rng, st);
    const int evCount = bus.size();
    const bool isVoid = (starter.gimmick == data::BallGimmick::VoidwalkerPortalMaster);
    const int portalRampsNeeded = isVoid ? 1 : 2;
    auto tryTriggerFloorPortal = [&](float fx, float fy) -> bool {
        if (secretPortalUsedFloor_ || secretPortalOpen_ || isInBonusRoom()) return false;
        if (world.inPlayfieldBallCount() <= 0 || isFloorOverlayActive()) return false;
        if (floorPortalRamps_ < portalRampsNeeded || !floorPortalDropBank_) return false;
        secretPortalUsedFloor_ = true;
        const bool firstDisc = (slot_ && !isPortalDiscovered(*slot_, static_cast<data::BiomeId>(r.currentBiomeId)));
        if (slot_) {
            markPortalDiscovered(*slot_, static_cast<data::BiomeId>(r.currentBiomeId));
            saveDirty_ = true;
        }
        cardShards_ += 1;
        r.runSecretVaults += 1;
        if (slot_) slot_->secretVaultsTriggered += 1;
        checkChallengesAndPersist();
        if (phase() == RunPhase::PrepBalls) {
            if (cardShards_ >= 3) grantCardShardReward(bus, rng);
            secretPortalOpen_ = true;
            secretPortalYPx_ = world.table().funnelTopYPx - 92.0f;
            secretPortalTimer_ = isVoid ? (kSecretPortalDurationSec + 6.0f) : kSecretPortalDurationSec;
            setStatus(firstDisc ? "PORTAL DISCOVERED! SHOOT IT!"
                                : (isVoid ? "VOID PORTAL OPEN! (24S)" : "SECRET PORTAL OPEN! (18S)"));
            bus.push({EventType::PortalEntered, kSecretPortalXPx, secretPortalYPx_, 1.2f, 0, 4});
        } else {
            const int vMult = isVoid ? 2 : 1;
            addXp(25 * vMult, world);
            addCoins(8 * vMult, world);
            setStatus("SECRET VAULT! +%dXP +%dC", 25 * vMult, 8 * vMult);
            bus.push({EventType::CardCast, fx, fy, 1.3f, 0, 5});
            if (cardShards_ >= 3) grantCardShardReward(bus, rng);
        }
        return true;
    };

    for (int i = 0; i < evCount; ++i) {
        const GameEvent& e = bus[i];
        switch (e.type) {
            case EventType::FlipperUp:
                if (flipProcCd_ <= 0.0f) {
                    flipProcCd_ = 0.50f;
                    ctx.fromBallFlipperHit = false;
                    fireRelicTriggers(data::TriggerKind::OnFlipper, e.xPx, e.yPx, ctx);
                }
                break;
            case EventType::FlipperHit:
                ctx.fromBallFlipperHit = true;
                fireRelicTriggers(data::TriggerKind::OnFlipper, e.xPx, e.yPx, ctx);
                ctx.fromBallFlipperHit = false;
                break;
            case EventType::BumperHit: {
                r.runBumpersHit += 1;
                const int combo = std::max(1, e.valueInt);
                r.runMaxCombo = std::max<int32_t>(r.runMaxCombo, combo);
                if (activeEncounterKind() == data::FloorEncounterKind::VaultHeist && phase() == RunPhase::BossBattle) {
                    encBumpersDone_ += 1;
                }
                if (activeEncounterKind() == data::FloorEncounterKind::SurvivalGauntlet && phase() == RunPhase::BossBattle) {
                    addCoins(1, world);
                }
                if (vaultRoomActive_) addCoins(2, world);
                if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) {
                    const int sMult = std::min(5, 1 + std::max(0, combo) / 3);
                    dailyGoalProgress_ += 120 * sMult;
                }
                if (slot_) {
                    slot_->totalBumpersHit += 1;
                    if (combo > slot_->maxComboEver) {
                        slot_->maxComboEver = combo;
                        if (combo == 25 || combo == 30 || combo == 40 || combo == 60) checkChallengesAndPersist();
                    }
                }
                if (starter.gimmick == data::BallGimmick::RicochetComboDouble) world.addCombo(1, 3.2f);
                const int32_t xpBefore = r.xp;
                const int odXpMult = (overdriveBoardTimer_ > 0.0f) ? 2 : 1;
                addXp((1 + teslaCount) * odXpMult, world);
                lastBumperXp_ = std::max(1, static_cast<int>(r.xp - xpBefore));
                addChargeAll(0.05f, world);
                fireRelicTriggers(data::TriggerKind::OnBumper, e.xPx, e.yPx, ctx);
                if (syn.volt >= 4 && (++voltHitCounter_ % 3) == 0 && phase() == RunPhase::BossBattle) {
                    boss.shockNearestMinion(20, e.xPx, e.yPx, bus, bossAccum);
                }
                if (starter.chainEveryNHits > 0 && (++voltCoreHitCounter_ % starter.chainEveryNHits) == 0) {
                    if (phase() == RunPhase::BossBattle) boss.shockNearestMinion(22, e.xPx, e.yPx, bus, bossAccum);
                    else addXp(10, world);
                }
                if (starter.gimmick == data::BallGimmick::PlasmaSpeedAoE && plasmaAoeCd_ <= 0.0f) {
                    if (const BallSnapshot* b = findPlayfieldBallEv(world)) {
                        if (std::hypot(b->vxPx, b->vyPx) >= 320.0f) {
                            plasmaAoeCd_ = 0.60f;
                            ctx.dealBossOrMinionDmg(22, e.xPx, e.yPx, 0x1u);
                            boss.shockNearestMinion(18, e.xPx, e.yPx, bus, bossAccum);
                        }
                    }
                }
                setStatus("COMBO %dX! (+%d%% XP)", combo, std::min(60, combo * 4));
                break;
            }
            case EventType::SlingshotHit:
                addXp(1, world);
                addChargeAll((e.tag == 2) ? 0.04f : 0.025f, world);
                if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) {
                    dailyGoalProgress_ += 60 * std::min(5, 1 + std::max(0, world.comboCount()) / 3);
                }
                if (e.tag == 2) {
                    setStatus(e.valueInt > 0 ? "KICKBACK! (%d LEFT)" : "KICKBACK SAVE!", e.valueInt);
                    fireKickbackRelics(e.xPx, e.yPx, ctx);
                }
                break;
            case EventType::SpinnerTick:
                addXp(1, world);
                addChargeAll(0.015f, world);
                if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) {
                    dailyGoalProgress_ += 25 * std::min(5, 1 + std::max(0, world.comboCount()) / 3);
                }
                fireRelicTriggers(data::TriggerKind::OnSpinner, e.xPx, e.yPx, ctx);
                break;
            case EventType::RampCleared:
                if (world.inPlayfieldBallCount() <= 0) break;
                r.runRampsCleared += 1;
                floorPortalRamps_ += 1;
                if (activeEncounterKind() == data::FloorEncounterKind::VaultHeist && phase() == RunPhase::BossBattle) {
                    encRampsDone_ += 1;
                }
                if (slot_) {
                    slot_->totalRampsCleared += 1;
                    if (slot_->totalRampsCleared == 40 || slot_->totalRampsCleared == 120) checkChallengesAndPersist();
                }
                addXp(8, world);
                addCoins(2, world);
                addChargeAll(0.14f, world);
                if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) {
                    dailyGoalProgress_ += 450 * std::min(5, 1 + std::max(0, world.comboCount()) / 3);
                }
                fireRelicTriggers(data::TriggerKind::OnRamp, e.xPx, e.yPx, ctx);
                if (!tryTriggerFloorPortal(e.xPx, e.yPx)) {
                    if (!secretPortalUsedFloor_ && phase() == RunPhase::PrepBalls &&
                        isCurrentBiomePortalDiscovered() &&
                        floorPortalRamps_ >= portalRampsNeeded && !floorPortalDropBank_) {
                        setStatus("PORTAL: CLEAR DROP BANK!");
                    } else {
                        setStatus("RAMP! +8XP +2C (2=KICK)");
                    }
                }
                break;
            case EventType::ComboStep:
                if (e.tag == 1) {
                    if (world.inPlayfieldBallCount() <= 0) break;
                    addCoins(2, world);
                    floorPortalDropBank_ = true;
                    if (activeEncounterKind() == data::FloorEncounterKind::VaultHeist && phase() == RunPhase::BossBattle) {
                        encDropsDone_ += 1;
                    }
                    if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) {
                        dailyGoalProgress_ += 600;
                    }
                    if (!tryTriggerFloorPortal(e.xPx, e.yPx)) {
                        if (!secretPortalUsedFloor_ && phase() == RunPhase::PrepBalls &&
                            isCurrentBiomePortalDiscovered()) {
                            const int rem = std::max(1, portalRampsNeeded - floorPortalRamps_);
                            setStatus("DROP BANK! %d RAMP FOR PORTAL", rem);
                        } else {
                            setStatus("DROP BANK! +2C");
                        }
                    }
                } else if (e.tag == 3) {
                    addCoins(3, world);
                    addXp(8, world);
                    if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) dailyGoalProgress_ += 500;
                    setStatus("LANE JACKPOT! +3C +8XP");
                } else if (e.tag == 4) {
                    if (run().handCardCount > 0) cardPowerBonus01_ = std::min(1.0f, cardPowerBonus01_ + 0.30f);
                    addXp(8, world);
                    if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) dailyGoalProgress_ += 400;
                    setStatus("LANE SURGE! +8XP +BOOST");
                }
                break;
            case EventType::BarrierHit:
                addChargeAll(0.045f, world);
                if (e.tag == 1) {
                    addXp(3, world);
                    fireRelicTriggers(data::TriggerKind::OnDropTarget, e.xPx, e.yPx, ctx);
                    setStatus("DROP TARGETS %d/3", e.valueInt);
                } else if (e.tag == 2) {
                    addXp(2, world);
                    fireRelicTriggers(data::TriggerKind::OnRollover, e.xPx, e.yPx, ctx);
                }
                break;
            case EventType::HoleCaptured:
                addChargeAll(0.10f, world);
                if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) dailyGoalProgress_ += 350;
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Shop) ||
                    e.tag == static_cast<uint8_t>(data::HoleKind::Battle)) {
                    addXp(8, world); addCoins(3, world);
                    setStatus("LOOT ALCOVE! +8XP +3C");
                } else if (e.tag == static_cast<uint8_t>(data::HoleKind::Secret)) {
                    const int vMult = (starter.gimmick == data::BallGimmick::VoidwalkerPortalMaster) ? 2 : 1;
                    addXp(12 * vMult, world); addCoins(5 * vMult, world);
                    r.runSecretVaults += 1;
                    if (slot_) slot_->secretVaultsTriggered += 1;
                    checkChallengesAndPersist();
                    setStatus("VAULT! +%dXP +%dC", 12 * vMult, 5 * vMult);
                } else if (e.tag == static_cast<uint8_t>(data::HoleKind::Overcharge)) {
                    cardPowerBonus01_ = std::min(1.0f, cardPowerBonus01_ + 0.35f);
                    for (int hi = 0; hi < std::min<int>(r.handCardCount, data::kMaxHandCards); ++hi) {
                        handCharge01_[hi] = 1.0f;
                    }
                    world.addCombo(2, 4.5f);
                    addXp(10, world);
                    setStatus("OVERCHARGE! +35%% CHARGE");
                } else if (e.tag == static_cast<uint8_t>(data::HoleKind::Bounty)) {
                    addCoins(10, world);
                    ctx.dealBossOrMinionDmg(40, e.xPx, e.yPx, 0x2u);
                    setStatus("BOUNTY! +10 COINS +40 DMG");
                } else if (e.tag == static_cast<uint8_t>(data::HoleKind::Warp)) {
                    world.addBallSaveTime(3.0f);
                    if (!world.isKickbackArmed()) world.setKickbackArmed(true);
                    addXp(12, world);
                    setStatus("WARP SURGE! +BALL SAVE");
                }
                break;
            case EventType::HoleEjected:
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Multiball)) {
                    if (e.valueInt == 1) { addXp(8, world); setStatus("BALL LOCKED! (1/2)"); }
                    else if (e.valueInt == 2) {
                        addXp(12, world); addChargeAll(0.15f, world);
                        r.runMultiballs += 1;
                        if (slot_) slot_->multiballsTriggered += 1;
                        checkChallengesAndPersist();
                        if (syn.swarm >= 2 && world.activeBallCount() < cfg::kMaxBalls) {
                            world.spawnPlayfieldBall(119.0f, 110.0f, -2.2f, 6.4f, BallType::Mini, false);
                        }
                        if (starter.gimmick == data::BallGimmick::RainbowChaos) {
                            uint8_t pool[data::kStarterBallCount]{};
                            int poolCount = 0;
                            for (int bIdx = 0; bIdx < data::kStarterBallCount; ++bIdx) {
                                const auto& bd = data::kStarterBalls[bIdx];
                                const bool unlocked = slot_ && isBallUnlocked(*slot_, bd.id);
                                if (unlocked || (!slot_ && !bd.hardOnly)) {
                                    pool[poolCount++] = static_cast<uint8_t>(bIdx);
                                }
                            }
                            if (poolCount == 0) {
                                for (int bIdx = 0; bIdx < data::kStarterBallCount; ++bIdx) {
                                    if (!data::kStarterBalls[bIdx].hardOnly) pool[poolCount++] = static_cast<uint8_t>(bIdx);
                                }
                            }
                            if (poolCount > 0) {
                                for (int bi = 0; bi < world.maxBalls(); ++bi) {
                                    const BallSnapshot& bs = world.ball(bi);
                                    if (!bs.active || bs.captured || bs.type == BallType::Mini) continue;
                                    const uint8_t pick = pool[rng.rangeInt(0, poolCount - 1)];
                                    const auto& pdef = data::kStarterBalls[pick];
                                    world.setBallVisual(bi, pick, pdef.contentSpriteIdx);
                                }
                            }
                        }
                        if (dailyObjectiveActive_ && dailySpec_.goalKind == DailyGoalKind::ScoreTarget) {
                            dailyGoalProgress_ += 1200;
                        }
                        setStatus((starter.gimmick == data::BallGimmick::ClusterFiveBall)
                                  ? "5-BALL OVERLOAD!"
                                  : ((starter.gimmick == data::BallGimmick::RainbowChaos)
                                     ? "RAINBOW MULTIBALL!" : "MULTIBALL UNLEASHED!"));
                    }
                }
                break;
            case EventType::BallSaved:
                setStatus("BALL SAVED! LAUNCH!");
                break;
            case EventType::BallDrained:
                fireRelicTriggers(data::TriggerKind::OnDrain, e.xPx, e.yPx, ctx);
                break;
            case EventType::NudgeWarn:
                if (e.tag == 11) setStatus("BARRIER PULSE!");
                else if (e.tag == 10) setStatus("BOSS JAMMED FLIPPERS!");
                else if (e.tag == 12) setStatus("SIPHON! -2 COINS!");
                break;
            case EventType::TiltTriggered:
                setStatus("TILT! FLIPPERS LOCKED");
                break;
            default: break;
        }
    }
}

bool GameState::castHandCard(int handIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    ActiveRunSave& r = mutRun();
    if (freePlayActive_ || !isPlayablePhase() || isFloorOverlayActive() || isInBonusRoom() || cardCastCooldown_ > 0.0f) return false;
    if (world.inPlayfieldBallCount() <= 0 || world.hasBallInShooter()) {
        setStatus("LAUNCH BALL FIRST!");
        return false;
    }
    if (handIdx < 0 || handIdx >= r.handCardCount) return false;
    const data::ItemDef* def = data::findItemById(r.handCardIds[handIdx]);
    if (!def) return false;

    const bool bossLive = (phase() == RunPhase::BossBattle && boss.isActive());
    const bool hasBossHull = (phase() == RunPhase::BossBattle && boss.hasActiveBossHull());
    if (def->op == data::EffectOp::CardBribeBreak) {
        if (!hasBossHull) { setStatus("USE %s IN BOSS FIGHT!", def->cardTag); return false; }
        if (def->valueA > 0.0f && r.coins < static_cast<int>(def->valueA)) {
            setStatus("NEED %dC FOR %s!", static_cast<int>(def->valueA), def->cardTag);
            return false;
        }
    } else if (def->op == data::EffectOp::CardDreadNuke) {
        if (!hasBossHull) { setStatus("USE %s IN BOSS FIGHT!", def->cardTag); return false; }
    } else if (def->op == data::EffectOp::CardExecuteMinions) {
        int liveMinions = 0;
        if (bossLive) {
            for (int m = 0; m < cfg::kMaxMinions; ++m) { if (boss.minion(m).active) ++liveMinions; }
        }
        if (liveMinions == 0) { setStatus("NO MINIONS TO EXEC!"); return false; }
    } else if (def->op == data::EffectOp::CardOverloadSockets) {
        int mounted = 0;
        for (int s = 0; s < cfg::kMaxSockets; ++s) { if (r.socketPieces[s] != 0) ++mounted; }
        if (mounted == 0 && (def->valueB <= 0.0f || !bossLive)) {
            setStatus("MOUNT A PIECE FIRST!");
            return false;
        }
    }

    cardCastCooldown_ = 1.0f;
    if (r.runCardsCastInAct < 255) r.runCardsCastInAct += 1;
    const bool isMk2 = (r.handCardUpgradedMask & (1u << handIdx)) != 0u;
    const BallSnapshot* primary = findPlayfieldBallEv(world);
    const auto& kick = world.table().kickoutSpawnPx;
    const float fx = primary ? primary->xPx : kick.x;
    const float fy = primary ? primary->yPx : kick.y;

    uint8_t tag = 0;
    if (def->op == data::EffectOp::CardOverdriveBoard) tag = 12;
    else if (def->rarity == data::ItemRarity::Cursed) tag = 8;
    else if (def->archetype == data::Archetype::Swarm) tag = 1;
    else if (def->archetype == data::Archetype::Kinetic) tag = 2;
    else if (def->archetype == data::Archetype::Greed) tag = 5;
    bus.push({EventType::CardCast, fx, fy, 1.0f, handIdx, tag});

    BossStepResult bossAccum{};
    const RunComputedStats st = computeStats(world);
    ItemActionContext ctx = makeActionCtx(world, boss, bossAccum, bus, rng, st);
    executeActiveCard(handIdx, *def, isMk2, ctx);
    if (def->op != data::EffectOp::CardChargeAll) cardPowerBonus01_ = 0.0f;
    fireRelicTriggers(data::TriggerKind::OnCardCast, fx, fy, ctx);

    const float echoChance = std::min(0.85f, st.cardEchoChance01 + (isMk2 ? 0.30f : 0.0f));
    if (echoChance > 0.001f && rng.chance(echoChance)) {
        handCharge01_[handIdx] = 1.0f;
        setStatus("ECHO! KEPT %s!", def->cardTag);
    } else {
        uint8_t newUpMask = 0u;
        int w = 0;
        for (int i = 0; i < r.handCardCount; ++i) {
            if (i == handIdx) continue;
            r.handCardIds[w] = r.handCardIds[i];
            r.handCardDurations[w] = r.handCardDurations[i];
            handCharge01_[w] = 1.0f;
            if ((r.handCardUpgradedMask & (1u << i)) != 0u) newUpMask |= static_cast<uint8_t>(1u << w);
            ++w;
        }
        for (int i = w; i < data::kMaxHandCards; ++i) {
            r.handCardIds[i] = 0; r.handCardDurations[i] = 0; handCharge01_[i] = 0.0f;
        }
        r.handCardCount = w;
        r.handCardUpgradedMask = newUpMask;
    }

    r.runBossDamage += bossAccum.bossDamageDealt;
    r.runMinionsKilled += bossAccum.minionsKilled;
    if (slot_) {
        slot_->barriersBroken += bossAccum.barriersBroken;
        slot_->totalMinionsKilled += bossAccum.minionsKilled;
        slot_->bestSingleHit = std::max<int32_t>(slot_->bestSingleHit, bossAccum.maxSingleHit);
    }
    if (bossAccum.xpEarned > 0) addXp(bossAccum.xpEarned, world);
    if (bossAccum.coinsEarned > 0) addCoins(bossAccum.coinsEarned, world);
    if (bossAccum.minionsKilled > 0 || bossAccum.barriersBroken > 0) checkChallengesAndPersist();
    return true;
}

void GameState::devFillAndChargeDeck(EventBus& bus) {
    ActiveRunSave& r = mutRun();
    for (int i = 0; i < r.handCardCount; ++i) handCharge01_[i] = 1.0f;
    cardCastCooldown_ = 0.0f;
    cardPowerBonus01_ = 1.0f;
    setStatus("DEV: +100%% CARD BOOST");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
}

bool GameState::devApplyGrant(int grantId, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    switch (grantId) {
        case 1:
            r.coins += 200;
            if (slot_ && r.coins > slot_->maxCoinsHeld) slot_->maxCoinsHeld = r.coins;
            setStatus("DEV: +200 RUN COINS");
            break;
        case 2:
            if (!slot_) return false;
            slot_->legendaryTokens += 500;
            setStatus("DEV: +500 LEGEND TOKENS");
            break;
        case 3:
            if (!slot_) return false;
            slot_->cosmicShards += 25;
            setStatus("DEV: +25 COSMIC SHARDS");
            break;
        case 4:
            devFillAndChargeDeck(bus);
            return true;
        case 5:
            if (!slot_) return false;
            slot_->freePlayUnlocked = 1;
            slot_->freePlayBoardsMask |= 0x03FFu;
            setStatus("DEV: FREE PLAY + 10 BOARDS!");
            break;
        case 6:
            if (!slot_) return false;
            slot_->hardModeUnlocked = 1;
            slot_->infiniteModeUnlocked = 1;
            slot_->unlockedBallsMask |= ((1u << data::kStarterBallCount) - 1u);
            setStatus("DEV: ALL 26 BALLS + MODES!");
            break;
        case 7:
            if (!slot_) return false;
            for (int i = 0; i < data::kItemCatalogCount; ++i) {
                unlockItem(*slot_, data::kItemCatalog[i].id);
            }
            setStatus("DEV: ALL 193 ITEMS UNLOCKED!");
            break;
        default:
            return false;
    }
    checkChallengesAndPersist();
    persistCheckpoint();
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    return true;
}

void GameState::grantCardShardReward(EventBus& bus, Rng& rng) {
    (void)rng;
    if (cardShards_ < 3) return;
    cardShards_ -= 3;
    ActiveRunSave& r = mutRun();
    r.xp += 15;
    r.coins += 4;
    if (slot_ && r.coins > slot_->maxCoinsHeld) slot_->maxCoinsHeld = r.coins;
    cardPowerBonus01_ = std::min(1.0f, cardPowerBonus01_ + 0.40f);
    setStatus("SHARD BURST! +15XP +4C +BST");
    bus.push({EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 5});
}

}
