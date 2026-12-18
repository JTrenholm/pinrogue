#include "core/game_state.h"

#include <algorithm>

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

} // namespace

void GameState::processPlayEvents(PinballWorld& world, BossSystem& boss,
                                  BossStepResult& bossAccum, EventBus& bus, Rng& rng) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const SynergyCounts syn = synergies();
    const int procMult = (syn.swarm >= 4) ? 2 : 1;
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const int teslaCount = countSocketPiece(data::TablePieceKind::TeslaCoil);

    for (int i = 0; i < bus.size(); ++i) {
        const GameEvent& e = bus[i];
        switch (e.type) {
            case EventType::BumperHit: {
                r.runBumpersHit += 1;
                r.runMaxCombo = std::max<int32_t>(r.runMaxCombo, std::max(1, e.valueInt));
                const int baseXp = 2 * std::min(std::max(1, e.valueInt), 3) + 2 * teslaCount;
                addXp(baseXp);
                addChargeAll(0.05f);
                if (hasRelicOp(data::EffectOp::BumperCoinMint)) addCoins(3 * procMult);
                if (hasRelicOp(data::EffectOp::BumperChainArc) && phase() == RunPhase::BossBattle) {
                    boss.shockNearestMinion(14 * procMult, e.xPx, e.yPx, bus, bossAccum);
                }
                if (syn.volt >= 4 && (++voltHitCounter_ % 3) == 0 && phase() == RunPhase::BossBattle) {
                    boss.shockNearestMinion(20, e.xPx, e.yPx, bus, bossAccum);
                }
                if (starter.chainEveryNHits > 0 && (++voltCoreHitCounter_ % starter.chainEveryNHits) == 0) {
                    if (phase() == RunPhase::BossBattle) {
                        boss.shockNearestMinion(22, e.xPx, e.yPx, bus, bossAccum);
                    } else {
                        addXp(10);
                    }
                }
                setStatus("BUMPER COMBO %dX!", std::max(1, e.valueInt));
                break;
            }
            case EventType::SlingshotHit:
                addXp(2);
                addChargeAll((e.tag == 2) ? 0.04f : 0.025f);
                if (e.tag == 2) setStatus("KICKBACK SAVE!");
                break;
            case EventType::SpinnerTick:
                addXp(1);
                addChargeAll(0.015f);
                if (skillChainStage_ == 0) {
                    skillChainStage_ = 1;
                    skillChainTimer_ = 9.0f;
                }
                break;
            case EventType::RampCleared:
                r.runRampsCleared += 1;
                addXp(25);
                addCoins(10);
                addChargeAll(0.14f);
                if (skillChainStage_ == 1 && skillChainTimer_ > 0.0f) {
                    skillChainStage_ = 2;
                    skillChainTimer_ = 9.0f;
                    setStatus("CHAIN 2/3! HIT DROP TARGET!");
                } else {
                    setStatus("RAMP CLEARED! +25 XP");
                }
                break;
            case EventType::BarrierHit:
                addChargeAll(0.045f);
                if (e.tag == 1) {
                    addXp(8);
                    if (skillChainStage_ == 2 && skillChainTimer_ > 0.0f) {
                        skillChainStage_ = 0;
                        skillChainTimer_ = 0.0f;
                        addXp(65);
                        addCoins(35);
                        cardShards_ += 1;
                        setStatus("SECRET VAULT! +65XP +35C");
                        bus.push({EventType::CardCast, e.xPx, e.yPx, 1.3f, 0, 5});
                        if (cardShards_ >= 3) grantCardShardReward(bus, rng);
                    } else {
                        setStatus("DROP TARGETS %d/3", e.valueInt);
                    }
                } else if (e.tag == 2) {
                    addXp(6);
                    if (hasRelicOp(data::EffectOp::AutoTurretFire)) {
                        if (phase() == RunPhase::BossBattle && boss.isActive()) {
                            bossAccum.bossDamageDealt += boss.dealExternalDamage(18 * procMult, e.xPx, e.yPx, 0x1u, bus);
                            setStatus("TURRET CANNON FIRE!");
                        } else {
                            addXp(12);
                            addCoins(5);
                            setStatus("TURRET BONUS +12XP!");
                        }
                    } else {
                        setStatus("TOP LANES %d/3", e.valueInt);
                    }
                }
                break;
            case EventType::HoleCaptured:
                addChargeAll(0.10f);
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Shop)) {
                    addXp(30);
                    addCoins(12);
                    setStatus("ALCOVE BONUS +30XP +12C!");
                }
                break;
            case EventType::HoleEjected:
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Multiball)) {
                    if (e.valueInt == 1) {
                        addXp(30);
                        setStatus("BALL LOCKED! (1/2)");
                    } else if (e.valueInt == 2) {
                        addXp(30);
                        addChargeAll(0.15f);
                        if (slot_) slot_->multiballsTriggered += 1;
                        if (syn.swarm >= 2 && world.activeBallCount() < cfg::kMaxBalls) {
                            world.spawnPlayfieldBall(119.0f, 110.0f, -2.2f, 6.4f, BallType::Mini, false);
                        }
                        setStatus("MULTIBALL UNLEASHED!");
                    }
                }
                break;
            case EventType::BallSaved:
                setStatus("BALL SAVED! LAUNCH!");
                break;
            case EventType::BallDrained:
                if (hasRelicOp(data::EffectOp::DrainShockwave) && phase() == RunPhase::BossBattle && boss.isActive()) {
                    bossAccum.bossDamageDealt += boss.dealExternalDamage(45 * procMult, e.xPx, e.yPx, 0x2u, bus);
                }
                break;
            case EventType::NudgeWarn:
                if (e.tag == 11) setStatus("BARRIER PULSE! BREAK SHIELD!");
                else if (e.tag == 10) setStatus("BOSS JAMMED FLIPPERS!");
                break;
            case EventType::TiltTriggered:
                setStatus("TILT! FLIPPERS LOCKED");
                break;
            default:
                break;
        }
    }
}

bool GameState::castHandCard(int handIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    if (!isPlayablePhase() || handIdx < 0 || handIdx >= r.handCardCount) return false;
    if (handCharge01_[handIdx] < 0.999f) return false;

    const data::ItemDef* def = data::findItemById(r.handCardIds[handIdx]);
    if (!def) return false;
    handCharge01_[handIdx] = 0.0f;

    const BallSnapshot* primary = findPlayfieldBallEv(world);
    const auto& kick = world.table().kickoutSpawnPx;
    const float fx = primary ? primary->xPx : kick.x;
    const float fy = primary ? primary->yPx : kick.y;

    uint8_t tag = 0;
    if (def->op == data::EffectOp::SpawnMiniSplit) tag = 1;
    else if (def->op == data::EffectOp::MagnetField) tag = 2;
    else if (def->op == data::EffectOp::OverclockBall) tag = 3;
    else if (def->op == data::EffectOp::RaiseAegisPost) tag = 4;
    else if (def->op == data::EffectOp::CoinBurstHit) tag = 5;
    else if (def->op == data::EffectOp::NovaBlast) tag = 6;
    else if (def->op == data::EffectOp::CastTurretSalvo) tag = 7;
    else if (def->op == data::EffectOp::CursedPactCast) tag = 8;
    bus.push({EventType::CardCast, fx, fy, 1.0f, handIdx, tag});

    switch (def->op) {
        case data::EffectOp::VoltSurge:
            if (world.activeBallCount() == 0) world.spawnPlayfieldBall(world.table().centerlineX, 220.0f, 0.0f, -9.0f, BallType::Volt);
            voltTimer_ = def->valueA;
            if (phase() == RunPhase::BossBattle && boss.isActive()) {
                r.runBossDamage += boss.dealExternalDamage(static_cast<int>(def->valueB), fx, fy, 0x1u, bus);
                setStatus(boss.isDefeated() ? "VOLT SHATTERED BOSS!" : "VOLT SURGE!");
            } else setStatus("VOLT SURGE!");
            break;
        case data::EffectOp::SpawnMiniSplit:
            if (world.activeBallCount() < cfg::kMaxBalls) {
                const float sx = primary ? std::max(24.0f, std::min(214.0f, fx + ((fx < 119.0f) ? 12.0f : -12.0f))) : kick.x;
                world.spawnPlayfieldBall(sx, primary ? std::max(44.0f, fy - 4.0f) : kick.y, (fx < 119.0f) ? 2.6f : -2.6f, -4.8f, BallType::Mini, false);
            }
            setStatus("SPLIT MINI BALL!");
            break;
        case data::EffectOp::MagnetField:  magnetTimer_ = def->valueA; setStatus("MAGNET FIELD ACTIVE!"); break;
        case data::EffectOp::OverclockBall: overclockActive_ = true; setStatus("OVERCLOCK! 1.4X SPD + 2X XP"); break;
        case data::EffectOp::RaiseAegisPost:
            world.triggerCenterPost(def->valueA, bus); world.setKickbackArmed(true);
            setStatus("AEGIS POST + KICKBACK!");
            break;
        case data::EffectOp::CoinBurstHit: {
            const int gain = std::max(15, world.comboCount() * static_cast<int>(def->valueA));
            addCoins(gain); setStatus("GOLD BURST! +%d COINS", gain);
            break;
        }
        case data::EffectOp::NovaBlast:
            addXp(25);
            if (phase() == RunPhase::BossBattle && boss.isActive()) {
                BossStepResult tmp{};
                r.runBossDamage += boss.dealExternalDamage(static_cast<int>(def->valueA), fx, fy, 0x1u, bus);
                boss.shockNearestMinion(static_cast<int>(def->valueB), fx, fy, bus, tmp);
                boss.shockNearestMinion(static_cast<int>(def->valueB), fx, fy, bus, tmp);
                r.runMinionsKilled += tmp.minionsKilled; addXp(tmp.xpEarned); addCoins(tmp.coinsEarned);
                setStatus("NOVA BLAST! %d DMG!", static_cast<int>(def->valueA));
            } else { world.addCombo(2, 4.0f); setStatus("NOVA BLAST! +25XP +2X!"); }
            break;
        case data::EffectOp::CastTurretSalvo:
            if (phase() == RunPhase::BossBattle && boss.isActive()) {
                BossStepResult tmp{};
                const int shotDmg = static_cast<int>(def->valueA), shots = std::max(1, static_cast<int>(def->valueB));
                r.runBossDamage += boss.dealExternalDamage(shotDmg * shots, boss.xPx(), boss.yPx(), 0x2u, bus);
                boss.shockNearestMinion(shotDmg, fx, fy, bus, tmp);
                r.runMinionsKilled += tmp.minionsKilled;
                setStatus("TURRET SALVO! %dX%d DMG!", shots, shotDmg);
            } else { addXp(30); addCoins(10); world.addCombo(2, 4.0f); setStatus("TURRET SALVO! +30XP +10C"); }
            break;
        case data::EffectOp::CursedPactCast:
            addCoins(static_cast<int>(def->valueB));
            if (phase() == RunPhase::BossBattle && boss.isActive()) {
                r.runBossDamage += boss.dealExternalDamage(static_cast<int>(def->valueA), fx, fy, 0x4u, bus);
                setStatus("CURSED PACT! %d DMG +25C", static_cast<int>(def->valueA));
            } else {
                addXp(60); r.dread01 = std::min(0.95f, r.dread01 + 0.18f);
                setStatus("PACT! +60XP +25C (+DREAD)");
            }
            break;
        default: break;
    }
    (void)rng;
    return true;
}

void GameState::devFillAndChargeDeck(EventBus& bus) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    grantItem(2);
    grantItem(3);
    for (int i = 0; i < r.handCardCount; ++i) handCharge01_[i] = 1.0f;
    setStatus("DEV: DECK FILLED + CHARGED");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
}

void GameState::grantCardShardReward(EventBus& bus, Rng& rng) {
    if (cardShards_ < 3) return;
    cardShards_ -= 3;
    const ActiveRunSave& r = run();
    for (int i = 0; i < data::kItemCatalogCount; ++i) {
        const auto& def = data::kItemCatalog[i];
        if (!isItemPoolUnlocked(i)) continue;
        if (def.kind == data::ItemKind::ActiveCard && r.handCardCount < data::kMaxHandCards) {
            bool owned = false;
            for (int c = 0; c < r.handCardCount; ++c) if (r.handCardIds[c] == def.id) owned = true;
            if (!owned && grantItem(def.id)) {
                setStatus("3 SHARDS: %s!", def.name);
                bus.push({EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 1});
                return;
            }
        }
    }
    static constexpr uint16_t kRelics[5] = {30, 31, 32, 33, 34};
    grantItem(kRelics[rng.rangeInt(0, 4)]);
    setStatus("3 SHARDS: BONUS RELIC!");
    bus.push({EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 1});
}

void GameState::tickDurations(data::ItemDuration target) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const uint8_t t = static_cast<uint8_t>(target);
    int writeCard = 0;
    for (int i = 0; i < r.handCardCount; ++i) {
        if (r.handCardDurations[i] == t) continue;
        r.handCardIds[writeCard] = r.handCardIds[i];
        r.handCardDurations[writeCard] = r.handCardDurations[i];
        handCharge01_[writeCard] = handCharge01_[i];
        ++writeCard;
    }
    for (int i = writeCard; i < data::kMaxHandCards; ++i) {
        r.handCardIds[i] = 0; r.handCardDurations[i] = 0; handCharge01_[i] = 0.0f;
    }
    r.handCardCount = writeCard;

    int writeRelic = 0;
    for (int i = 0; i < r.relicCount; ++i) {
        if (r.relicDurations[i] == t) continue;
        r.relicIds[writeRelic] = r.relicIds[i];
        r.relicDurations[writeRelic] = r.relicDurations[i];
        ++writeRelic;
    }
    for (int i = writeRelic; i < data::kMaxRunRelics; ++i) {
        r.relicIds[i] = 0; r.relicDurations[i] = 0;
    }
    r.relicCount = writeRelic;

    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        if (r.socketPieces[s] != 0 && r.socketDurations[s] == t) {
            r.socketPieces[s] = 0;
            r.socketDurations[s] = 0;
        }
    }
}

void GameState::handleDiveSacrifice(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r.runDivesUsed += 1;
    const int keepCombo = world.comboCount() / 2;
    world.sacrificeActiveBalls(bus);
    if (keepCombo > 0) world.addCombo(keepCombo, 6.0f);
    const int bonusXp = 25 + 10 * static_cast<int>(r.floorNum);
    r.xp += bonusXp;
    if (hasRelicOp(data::EffectOp::DrainShockwave) && phase() == RunPhase::BossBattle && boss.isActive()) {
        r.runBossDamage += boss.dealExternalDamage(45, 119.0f, 200.0f, 0x2u, bus);
    }
    tickDurations(data::ItemDuration::OneBall);
    overclockActive_ = false;
    twinCompanionSpawned_ = false;
    r.prepBallsLeft = std::max<int32_t>(0, r.prepBallsLeft - 1);
    if (r.prepBallsLeft > 0) {
        r.phase = static_cast<uint8_t>(RunPhase::LevelUpDraft);
        rollOffers(false, false, rng);
        setStatus("DIVE! +%d XP (KEEP %dX)!", bonusXp, std::max(1, keepCombo));
        snapshotLaunchCheckpoint();
    } else {
        enterBossBattle(world, boss, false, bus);
    }
}

} // namespace core
