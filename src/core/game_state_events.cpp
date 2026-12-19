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

} // namespace

void GameState::processFreePlayEvents(PinballWorld& world, EventBus& bus) {
    const int evCount = bus.size();
    const int mult = std::max(1, world.comboCount());
    for (int i = 0; i < evCount; ++i) {
        const GameEvent& e = bus[i];
        switch (e.type) {
            case EventType::BumperHit:
                freePlayScore_ += 100 * std::max(1, e.valueInt);
                setStatus("BUMPER %dX! +%d", std::max(1, e.valueInt), 100 * std::max(1, e.valueInt));
                break;
            case EventType::SlingshotHit:
                freePlayScore_ += 50 * mult;
                break;
            case EventType::SpinnerTick:
                freePlayScore_ += 35 * mult;
                break;
            case EventType::RampCleared:
                freePlayScore_ += 1200 * mult;
                setStatus("RAMP! +%d", 1200 * mult);
                break;
            case EventType::BarrierHit:
                freePlayScore_ += ((e.tag == 1) ? 300 : 250) * mult;
                break;
            case EventType::ComboStep:
                if (e.tag == 1) freePlayScore_ += 2500 * mult;
                else if (e.tag == 2) freePlayScore_ += 1500 * mult;
                break;
            case EventType::HoleCaptured:
                freePlayScore_ += 1000 * mult;
                setStatus("ALCOVE! +%d", 1000 * mult);
                break;
            case EventType::HoleEjected:
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Multiball) && e.valueInt == 2) {
                    freePlayScore_ += 3000;
                    setStatus("MULTIBALL! +3000");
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

    for (int i = 0; i < evCount; ++i) {
        const GameEvent& e = bus[i];
        switch (e.type) {
            case EventType::FlipperUp:
                if (flipProcCd_ <= 0.0f) {
                    flipProcCd_ = 0.50f;
                    fireRelicTriggers(data::TriggerKind::OnFlipper, e.xPx, e.yPx, ctx);
                }
                break;
            case EventType::BumperHit: {
                r.runBumpersHit += 1;
                const int combo = std::max(1, e.valueInt);
                r.runMaxCombo = std::max<int32_t>(r.runMaxCombo, combo);
                if (activeEncounterKind() == data::FloorEncounterKind::VaultHeist && phase() == RunPhase::BossBattle) {
                    encBumpersDone_ += 1;
                }
                if (slot_) {
                    slot_->totalBumpersHit += 1;
                    if (combo > slot_->maxComboEver) {
                        slot_->maxComboEver = combo;
                        if (combo == 20 || combo == 35 || combo == 55) checkChallengesAndPersist();
                    }
                }
                addXp(1 * std::min(combo, 3) + teslaCount, world);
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
                setStatus("BUMPER COMBO %dX!", combo);
                break;
            }
            case EventType::SlingshotHit:
                addXp(1, world);
                addChargeAll((e.tag == 2) ? 0.04f : 0.025f, world);
                if (e.tag == 2) setStatus("KICKBACK SAVE!");
                break;
            case EventType::SpinnerTick:
                addXp(1, world);
                addChargeAll(0.015f, world);
                fireRelicTriggers(data::TriggerKind::OnSpinner, e.xPx, e.yPx, ctx);
                if (skillChainStage_ == 0) { skillChainStage_ = 1; skillChainTimer_ = 9.0f; }
                break;
            case EventType::RampCleared:
                r.runRampsCleared += 1;
                if (activeEncounterKind() == data::FloorEncounterKind::VaultHeist && phase() == RunPhase::BossBattle) {
                    encRampsDone_ += 1;
                }
                if (slot_) {
                    slot_->totalRampsCleared += 1;
                    if (slot_->totalRampsCleared == 25 || slot_->totalRampsCleared == 100) checkChallengesAndPersist();
                }
                addXp(18, world);
                addCoins(5, world);
                addChargeAll(0.14f, world);
                fireRelicTriggers(data::TriggerKind::OnRamp, e.xPx, e.yPx, ctx);
                if (skillChainStage_ == 1 && skillChainTimer_ > 0.0f) {
                    skillChainStage_ = 2; skillChainTimer_ = 9.0f;
                    setStatus("CHAIN 2/3! HIT DROP!");
                } else setStatus("RAMP! +18XP +5C");
                break;
            case EventType::ComboStep:
                if (e.tag == 1) {
                    addCoins(4, world);
                    if (activeEncounterKind() == data::FloorEncounterKind::VaultHeist && phase() == RunPhase::BossBattle) {
                        encDropsDone_ += 1;
                    }
                    setStatus("DROP BANK! +4C");
                }
                break;
            case EventType::BarrierHit:
                addChargeAll(0.045f, world);
                if (e.tag == 1) {
                    addXp(5, world);
                    fireRelicTriggers(data::TriggerKind::OnDropTarget, e.xPx, e.yPx, ctx);
                    if (skillChainStage_ == 2 && skillChainTimer_ > 0.0f) {
                        skillChainStage_ = 0; skillChainTimer_ = 0.0f;
                        addXp(55, world); addCoins(24, world);
                        cardShards_ += 1; r.runSecretVaults += 1;
                        if (slot_) slot_->secretVaultsTriggered += 1;
                        checkChallengesAndPersist();
                        setStatus("SECRET VAULT! +55XP +24C");
                        bus.push({EventType::CardCast, e.xPx, e.yPx, 1.3f, 0, 5});
                        if (cardShards_ >= 3) grantCardShardReward(bus, rng);
                    } else setStatus("DROP TARGETS %d/3", e.valueInt);
                } else if (e.tag == 2) {
                    addXp(4, world);
                    fireRelicTriggers(data::TriggerKind::OnRollover, e.xPx, e.yPx, ctx);
                }
                break;
            case EventType::HoleCaptured:
                addChargeAll(0.10f, world);
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Shop) ||
                    e.tag == static_cast<uint8_t>(data::HoleKind::Battle)) {
                    addXp(18, world); addCoins(8, world);
                    setStatus("ALCOVE +18XP +8C!");
                } else if (e.tag == static_cast<uint8_t>(data::HoleKind::Secret)) {
                    addXp(20, world); addCoins(15, world);
                    r.runSecretVaults += 1;
                    if (slot_) slot_->secretVaultsTriggered += 1;
                    checkChallengesAndPersist();
                    setStatus("VAULT +20XP +15C!");
                }
                break;
            case EventType::HoleEjected:
                if (e.tag == static_cast<uint8_t>(data::HoleKind::Multiball)) {
                    if (e.valueInt == 1) { addXp(18, world); setStatus("BALL LOCKED! (1/2)"); }
                    else if (e.valueInt == 2) {
                        addXp(20, world); addChargeAll(0.15f, world);
                        r.runMultiballs += 1;
                        if (slot_) slot_->multiballsTriggered += 1;
                        checkChallengesAndPersist();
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
    if (freePlayActive_ || !isPlayablePhase() || handIdx < 0 || handIdx >= r.handCardCount) return false;
    if (handCharge01_[handIdx] < 0.999f) return false;
    const data::ItemDef* def = data::findItemById(r.handCardIds[handIdx]);
    if (!def) return false;

    handCharge01_[handIdx] = 0.0f;
    if (r.runCardsCastInAct < 255) r.runCardsCastInAct += 1;
    const bool isMk2 = (r.handCardUpgradedMask & (1u << handIdx)) != 0u;
    const BallSnapshot* primary = findPlayfieldBallEv(world);
    const auto& kick = world.table().kickoutSpawnPx;
    const float fx = primary ? primary->xPx : kick.x;
    const float fy = primary ? primary->yPx : kick.y;

    uint8_t tag = 0;
    if (def->archetype == data::Archetype::Swarm) tag = 1;
    else if (def->archetype == data::Archetype::Kinetic) tag = 2;
    else if (def->archetype == data::Archetype::Greed) tag = 5;
    else if (def->rarity == data::ItemRarity::Cursed) tag = 8;
    bus.push({EventType::CardCast, fx, fy, 1.0f, handIdx, tag});

    BossStepResult bossAccum{};
    const RunComputedStats st = computeStats(world);
    ItemActionContext ctx = makeActionCtx(world, boss, bossAccum, bus, rng, st);
    executeActiveCard(handIdx, *def, isMk2, ctx);
    fireRelicTriggers(data::TriggerKind::OnCardCast, fx, fy, ctx);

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
    setStatus("DEV: OWNED CARDS CHARGED");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
}

bool GameState::devApplyGrant(int grantId, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    switch (grantId) {
        case 1: // +200 COINS
            r.coins += 200;
            if (slot_ && r.coins > slot_->maxCoinsHeld) slot_->maxCoinsHeld = r.coins;
            setStatus("DEV: +200 RUN COINS");
            break;
        case 2: // +500 L-TOK
            if (!slot_) return false;
            slot_->legendaryTokens += 500;
            setStatus("DEV: +500 LEGEND TOKENS");
            break;
        case 3: // +25 SHARDS
            if (!slot_) return false;
            slot_->cosmicShards += 25;
            setStatus("DEV: +25 COSMIC SHARDS");
            break;
        case 4: // CHARGE HAND
            devFillAndChargeDeck(bus);
            return true;
        case 5: // UNLOCK FREE PLAY + 10 BOARDS
            if (!slot_) return false;
            slot_->freePlayUnlocked = 1;
            slot_->freePlayBoardsMask |= 0x03FFu;
            setStatus("DEV: FREE PLAY + 10 BOARDS!");
            break;
        case 6: // UNLOCK ALL 16 BALLS + HARD/INF
            if (!slot_) return false;
            slot_->hardModeUnlocked = 1;
            slot_->infiniteModeUnlocked = 1;
            slot_->unlockedBallsMask |= 0xFFFFu;
            setStatus("DEV: ALL 16 BALLS + MODES!");
            break;
        case 7: // UNLOCK ALL 185 ITEMS
            if (!slot_) return false;
            for (int i = 0; i < data::kItemCatalogCount; ++i) {
                unlockItem(*slot_, data::kItemCatalog[i].id);
            }
            setStatus("DEV: ALL 185 ITEMS UNLOCKED!");
            break;
        default:
            return false;
    }
    checkChallengesAndPersist();
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    return true;
}

void GameState::grantCardShardReward(EventBus& bus, Rng& rng) {
    (void)rng;
    if (cardShards_ < 3) return;
    cardShards_ -= 3;
    ActiveRunSave& r = mutRun();
    r.xp += 35;
    r.coins += 15;
    if (slot_ && r.coins > slot_->maxCoinsHeld) slot_->maxCoinsHeld = r.coins;
    for (int c = 0; c < r.handCardCount; ++c) {
        handCharge01_[c] = std::min(1.0f, handCharge01_[c] + 0.50f);
    }
    setStatus("SHARD BURST! +35XP +15C");
    bus.push({EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 5});
}

} // namespace core
