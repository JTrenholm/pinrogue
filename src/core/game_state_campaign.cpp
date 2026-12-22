#include "core/game_state.h"

#include <algorithm>
#include <cmath>

#include "core/daily_save.h"
#include "core/seed_codec.h"

namespace core {
namespace {

void recordDailyOutcome(const ActiveRunSave& r, bool victory) {
    if ((r.modeFlags & kModeFlagDaily) == 0u) return;
    const uint32_t ymd = currentLocalYmd();
    DailyRecord rec{};
    loadDailyRecord(ymd, rec);
    rec.ymd = ymd;
    rec.attempts += 1;
    if (r.floorNum > rec.bestFloor) rec.bestFloor = r.floorNum;
    if (r.runBossDamage > rec.bestBossDmg) rec.bestBossDmg = r.runBossDamage;
    if (victory) rec.cleared = 1u;
    saveDailyRecord(rec);
}

}

void GameState::rollRouletteOptions(Rng& rng) {
    ActiveRunSave& r = mutRun();
    const int count = data::kFloorMutatorCount;
    const int a = rng.rangeInt(0, count - 1);
    int b = rng.rangeInt(0, count - 2);
    if (b >= a) ++b;
    r.nextOptionA = static_cast<uint8_t>(a);
    r.nextOptionB = static_cast<uint8_t>(b);

    const int nextFloor = static_cast<int>(r.floorNum) + 1;
    const int floorInAct = miniActFloorInAct(nextFloor, isInfiniteMode());
    if (floorInAct >= 2) {
        r.nextBiomeA = r.nextBiomeB = r.currentBiomeId;
        const bool skipWarp = data::getTableForBiome(static_cast<data::BiomeId>(r.currentBiomeId)).hasWarpPair;
        int kindA = rng.rangeInt(0, 3);
        if (skipWarp && kindA == 1) kindA = 2;
        int kindB = (kindA + rng.rangeInt(1, 3)) & 3;
        if (skipWarp && kindB == 1) kindB = (kindA == 0) ? 2 : 0;
        if (kindB == kindA) kindB = (kindA + 1) & 3;
        r.nextVariantA = static_cast<uint8_t>(kindA | (rng.rangeInt(0, 15) << 2));
        r.nextVariantB = static_cast<uint8_t>(kindB | (rng.rangeInt(0, 15) << 2));
        return;
    }

    r.nextVariantA = r.nextVariantB = 0;
    if (!isInfiniteMode() && nextFloor >= 17 && nextFloor <= 20) {
        r.nextBiomeA = r.nextBiomeB = static_cast<uint8_t>(data::BiomeId::CosmicCore);
        return;
    }

    data::BiomeId cands[data::kBiomeCount]{};
    int candCount = 0;
    const bool allowCosmic = isInfiniteMode();
    for (int i = 0; i < data::kBiomeCount; ++i) {
        const auto bid = static_cast<data::BiomeId>(i);
        if (!allowCosmic && !data::isStandardActBiome(bid)) continue;
        if ((r.visitedBiomesMask & (1u << i)) == 0u) cands[candCount++] = bid;
    }
    if (candCount < 2) {
        r.visitedBiomesMask = static_cast<uint16_t>(1u << r.currentBiomeId);
        candCount = 0;
        for (int i = 0; i < data::kBiomeCount; ++i) {
            const auto bid = static_cast<data::BiomeId>(i);
            if (!allowCosmic && !data::isStandardActBiome(bid)) continue;
            if (i != static_cast<int>(r.currentBiomeId)) cands[candCount++] = bid;
        }
    }
    for (int i = candCount - 1; i > 0; --i) std::swap(cands[i], cands[rng.rangeInt(0, i)]);
    r.nextBiomeA = static_cast<uint8_t>(cands[0]);
    r.nextBiomeB = static_cast<uint8_t>((candCount > 1) ? cands[1] : cands[0]);
}

int GameState::roulettePickCost() const {
    return 1 << std::min<int>(3, static_cast<int>(run().roulettePicksUsed));
}

void GameState::enterBoardRoulette(EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::BetweenShop) return;
    ActiveRunSave& r = mutRun();
    if (isDailyMode() || isSeededMode()) {
        rng.seed(r.runSeed ^ (static_cast<uint32_t>(r.floorNum) * 0x9E3779B9u + 7u));
    }
    rollRouletteOptions(rng);
    r.phase = static_cast<uint8_t>(RunPhase::BoardRoulette);
    setStatus("PICK BOARD (%dL) OR SPIN!", roulettePickCost());
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    snapshotLaunchCheckpoint();
}

bool GameState::applyRouletteChoice(int optIdx, bool isFreeSpin, PinballWorld& world, BossSystem& boss, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    const uint8_t prevBiome = r.currentBiomeId;
    r.currentMutatorId = (optIdx == 0) ? r.nextOptionA : r.nextOptionB;
    r.currentBiomeId = (optIdx == 0) ? r.nextBiomeA : r.nextBiomeB;
    const bool switchedBoard = (r.currentBiomeId != prevBiome);
    r.activeFloorVariant = (optIdx == 0) ? r.nextVariantA : r.nextVariantB;
    r.visitedBiomesMask |= static_cast<uint16_t>(1u << r.currentBiomeId);
    r.floorNum += 1;
    r.shopRerollsThisFloor = 0;
    r.prepBallsLeft = 3 + computeStats(world).extraPrepBalls;
    r.bossHullHearts = std::min<int32_t>(computeStats(world).maxHullHearts, std::max<int32_t>(1, r.bossHullHearts));
    r.dread01 = 0.0f;
    r.encounterKind = static_cast<uint8_t>(data::encounterKindForFloor(r.floorNum, r.runSeed));

    const auto biome = static_cast<data::BiomeId>(r.currentBiomeId);
    prepareFloorLaunch(world, biome, static_cast<data::FloorMutatorId>(r.currentMutatorId),
                       r.floorNum, r.activeFloorVariant);

    bool hasPiece = false;
    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        if (r.socketPieces[s] != 0) { hasPiece = true; break; }
    }

    const auto enc = static_cast<data::FloorEncounterKind>(r.encounterKind);
    if (enc == data::FloorEncounterKind::SurvivalGauntlet ||
        enc == data::FloorEncounterKind::VaultHeist ||
        enc == data::FloorEncounterKind::MinionSiege) {
        enterFloorEncounter(world, boss, bus);
        boardIntroActive_ = true;
        forgeActive_ = switchedBoard && hasAnyUpgradeableItem();
        relocatingSockets_ = false;
        relocateFromSocket_ = -1;
        return true;
    }

    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    boardIntroActive_ = true;
    forgeActive_ = switchedBoard && hasAnyUpgradeableItem();
    relocatingSockets_ = hasPiece;
    relocateFromSocket_ = -1;
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    setStatus(hasPiece ? "NEW BOARD! MOVE/DEL PIECES"
                       : (isFreeSpin ? "SPUN F%d %s:%s" : "F%d %s:%s"),
              r.floorNum, data::biomeShortName(biome), mut.name);
    bus.push({EventType::CardCast, 119.0f, 180.0f, 1.1f, 0, static_cast<uint8_t>(isFreeSpin ? 1 : 0)});
    snapshotLaunchCheckpoint();
    return true;
}

bool GameState::pickRouletteOption(int optIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    (void)rng;
    const int cost = roulettePickCost();
    if (phase() != RunPhase::BoardRoulette || !slot_ || slot_->legendaryTokens < cost) return false;
    slot_->legendaryTokens -= cost;
    ActiveRunSave& r = mutRun();
    if (r.roulettePicksUsed < 255) r.roulettePicksUsed += 1;
    return applyRouletteChoice(optIdx, false, world, boss, bus);
}

void GameState::applyFreeRoulettePick(int optIdx, PinballWorld& world, BossSystem& boss, EventBus& bus) {
    if (phase() != RunPhase::BoardRoulette) return;
    applyRouletteChoice((optIdx == 0) ? 0 : 1, true, world, boss, bus);
}

void GameState::spinFreeRoulette(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    applyFreeRoulettePick(rng.chance(0.5f) ? 0 : 1, world, boss, bus);
}

void GameState::tickDurations(data::ItemDuration target) {
    ActiveRunSave& r = mutRun();
    const uint8_t t = static_cast<uint8_t>(target);
    int writeCard = 0;
    uint8_t newUpMask = 0u;
    for (int i = 0; i < r.handCardCount; ++i) {
        if (r.handCardDurations[i] == t) continue;
        r.handCardIds[writeCard] = r.handCardIds[i];
        r.handCardDurations[writeCard] = r.handCardDurations[i];
        handCharge01_[writeCard] = handCharge01_[i];
        if ((r.handCardUpgradedMask & (1u << i)) != 0u) newUpMask |= static_cast<uint8_t>(1u << writeCard);
        ++writeCard;
    }
    for (int i = writeCard; i < data::kMaxHandCards; ++i) {
        r.handCardIds[i] = 0; r.handCardDurations[i] = 0; handCharge01_[i] = 0.0f;
    }
    r.handCardCount = writeCard;
    r.handCardUpgradedMask = newUpMask;

    int writeRelic = 0;
    uint16_t newRelicUpMask = 0u;
    const uint16_t oldRelicUpMask = slot_ ? getRelicUpgradedMask(*slot_) : fallbackRelicUpMask_;
    for (int i = 0; i < r.relicCount; ++i) {
        if (r.relicDurations[i] == t) continue;
        r.relicIds[writeRelic] = r.relicIds[i];
        r.relicDurations[writeRelic] = r.relicDurations[i];
        if ((oldRelicUpMask & (1u << i)) != 0u && writeRelic < 16) newRelicUpMask |= static_cast<uint16_t>(1u << writeRelic);
        ++writeRelic;
    }
    for (int i = writeRelic; i < data::kMaxRunRelics; ++i) { r.relicIds[i] = 0; r.relicDurations[i] = 0; }
    r.relicCount = writeRelic;
    if (slot_) setRelicUpgradedMask(*slot_, newRelicUpMask);
    else fallbackRelicUpMask_ = newRelicUpMask;

    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        if (r.socketPieces[s] != 0 && r.socketDurations[s] == t) {
            r.socketPieces[s] = 0; r.socketDurations[s] = 0;
            if (slot_) setSocketUpgraded(*slot_, s, false);
            else fallbackSocketUpMask_ &= static_cast<uint8_t>(~(1u << s));
        }
    }
}

void GameState::handleDiveSacrifice(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    if (freePlayActive_ || dailyObjectiveActive_ || phase() != RunPhase::PrepBalls || isFloorOverlayActive() || isInBonusRoom() ||
        world.inPlayfieldBallCount() <= 0 || world.hasBallInShooter() ||
        world.ballSaveTimer() > 0.0f || world.isBallSaveRescuing()) {
        return;
    }
    ActiveRunSave& r = mutRun();
    r.runDivesUsed += 1;
    if (slot_) slot_->totalSacrifices += 1;
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    if (starter.gimmick == data::BallGimmick::ReaperSacrificeDmg) r.baseDamageBonus += 8;

    BossStepResult bossAccum{};
    const RunComputedStats st = computeStats(world);
    ItemActionContext ctx = makeActionCtx(world, boss, bossAccum, bus, rng, st);
    fireRelicTriggers(data::TriggerKind::OnSacrifice, 119.0f, 200.0f, ctx);
    r.runBossDamage += bossAccum.bossDamageDealt;
    checkChallengesAndPersist();

    const int keepCombo = world.comboCount() / 2;
    world.sacrificeActiveBalls(bus);
    if (keepCombo > 0) world.addCombo(keepCombo, 6.0f);
    const int bonusXp = 12 + 4 * static_cast<int>(r.floorNum);
    r.xp += bonusXp;
    tickDurations(data::ItemDuration::OneBall);
    overclockActive_ = false; twinCompanionSpawned_ = false;
    r.prepBallsLeft = std::max<int32_t>(0, r.prepBallsLeft - 1);
    if (r.prepBallsLeft > 0) {
        r.phase = static_cast<uint8_t>(RunPhase::LevelUpDraft);
        rollOffers(false, false, rng);
        setStatus("DIVE! +%d XP (KEEP %dX)!", bonusXp, std::max(1, keepCombo));
        snapshotLaunchCheckpoint();
    } else enterPreBossDraftOrBattle(world, boss, false, bus, rng);
}

void GameState::completeEncounterVictory(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    ActiveRunSave& r = mutRun();
    const int tokens = 0;
    const int encCoins = 12 + std::min<int>(8, static_cast<int>(r.floorNum) / 2);
    r.coins += encCoins;
    r.runLegendEarned += tokens;
    r.runEncountersCleared += 1;
    r.xp = 0;
    if (slot_) {
        slot_->legendaryTokens += tokens;
        slot_->encountersClearedTotal += 1;
        slot_->bestFloor = std::max<int32_t>(slot_->bestFloor, r.floorNum + 1);
        if (isHardMode()) slot_->hardBestFloor = std::max<int32_t>(slot_->hardBestFloor, r.floorNum + 1);
        if (isInfiniteMode()) slot_->infiniteBestFloor = std::max<int32_t>(slot_->infiniteBestFloor, r.floorNum + 1);
        evaluateChallenges(*slot_, buildChallengeSnapshot(), toasts_);
    }
    BossStepResult dummyAcc{};
    const RunComputedStats st = computeStats(world);
    ItemActionContext ctx = makeActionCtx(world, boss, dummyAcc, bus, rng, st);
    fireRelicTriggers(data::TriggerKind::OnFloorClear, 119.0f, 150.0f, ctx);
    boss.reset();
    clearBonusRoomState();
    encTargetTimer_ = 0.0f;
    world.clearBalls();
    const cfg::TuningConfig savedTune = world.tuning();
    const int floorInAct = miniActFloorInAct(r.floorNum, isInfiniteMode());
    world.init(data::buildFloorTable(static_cast<data::BiomeId>(r.currentBiomeId), floorInAct,
                                     r.activeFloorVariant, nullptr, r.runSeed, r.floorNum), savedTune);
    world.setBossArenaActive(false);
    tickDurations(data::ItemDuration::OneBoard);
    r.shopRerollsThisFloor = 0;
    r.phase = static_cast<uint8_t>(RunPhase::BetweenShop);
    if (isDailyMode() || isSeededMode()) {
        rng.seed(r.runSeed ^ (static_cast<uint32_t>(r.floorNum) * 0x85EBCA6Bu + 13u));
    }
    rollShopMerchant(rng);
    rollOffers(true, false, rng);
    setStatus(tokens > 0 ? "CLEARED! +%dC +%dL" : "CLEARED! +%dC!", encCoins, tokens);
    bus.push({EventType::CardCast, 119.0f, 140.0f, 1.3f, tokens, 11});
    snapshotLaunchCheckpoint();
}

void GameState::completeBossVictory(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    world.setBossArenaActive(false);
    ActiveRunSave& r = mutRun();
    const SynergyCounts syn = synergies();
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const bool isMajor = boss.def().isMegaBoss || boss.def().isFinalBoss || ((r.floorNum % 4) == 0);
    int tokens = boss.def().isFinalBoss ? 3 : 1;
    if (isHardMode() && isMajor) tokens += 1;
    if (syn.greed >= 4 && isMajor) tokens += 1;
    const int shards = boss.def().rewardCosmicShards;
    const int bountyCoins = 8 + std::min<int>(10, static_cast<int>(r.floorNum));
    r.coins += bountyCoins;
    r.xp = 0;
    r.runLegendEarned += tokens;

    if (!boss.def().isMegaBoss && !boss.def().isFinalBoss) {
        r.foughtBossesMask |= (1u << static_cast<uint8_t>(boss.def().id));
        uint32_t all8 = 0u;
        for (int i = 0; i < data::kFloorBossPoolCount; ++i) all8 |= (1u << static_cast<uint8_t>(data::kFloorBossPool[i]));
        if ((r.foughtBossesMask & all8) == all8) r.foughtBossesMask = 0u;
    }
    if (starter.gimmick == data::BallGimmick::VampireHullHeal && ((++runBossKillsForVampire_ % 3) == 0)) {
        r.bossHullHearts = std::min<int32_t>(6, r.bossHullHearts + 1);
    }
    if ((r.floorNum % 4) == 0) {
        if (r.runCardsCastInAct == 0) r.runActNoCardCleared = 1;
        r.runCardsCastInAct = 0;
    }
    if (isHardMode() && countCursedItems(r) >= 3) runHardBossWith3Curses_ = 1;

    bool unlockedModes = false;
    const bool isCampaignEnd = (r.floorNum == 20 && boss.def().isFinalBoss && !isInfiniteMode());
    if (slot_) {
        slot_->legendaryTokens += tokens; slot_->cosmicShards += shards; slot_->bossesDefeated += 1;
        slot_->bestFloor = std::max<int32_t>(slot_->bestFloor, r.floorNum + 1);
        if (isHardMode()) slot_->hardBestFloor = std::max<int32_t>(slot_->hardBestFloor, r.floorNum + 1);
        slot_->maxComboEver = std::max<int32_t>(slot_->maxComboEver, r.runMaxCombo);
        slot_->maxCoinsHeld = std::max<int32_t>(slot_->maxCoinsHeld, r.coins);
        if (isInfiniteMode()) slot_->infiniteBestFloor = std::max<int32_t>(slot_->infiniteBestFloor, r.floorNum + 1);
        const int fightSec = std::max(1, static_cast<int>(std::ceil(bossFightSec_)));
        if (slot_->fastestBossSec == 0 || fightSec < slot_->fastestBossSec) slot_->fastestBossSec = fightSec;
        if (r.runBossFlawless && r.bossHullHearts >= 3) slot_->flawlessBosses += 1;
        if ((r.floorNum % 4) == 0 || boss.def().isMegaBoss || boss.def().isFinalBoss) {
            const uint16_t bBit = static_cast<uint16_t>(1u << r.currentBiomeId);
            if ((slot_->clearedBiomesMask & bBit) == 0u) {
                slot_->clearedBiomesMask |= bBit;
                unlockBiomeMegaRewards(*slot_, static_cast<data::BiomeId>(r.currentBiomeId), toasts_);
            }
        }
        const auto ball = static_cast<data::StarterBallId>(r.starterBallId);
        if (r.floorNum >= 8) awardBallCompletionMark(*slot_, ball, 0, toasts_);
        if (r.floorNum >= 16) awardBallCompletionMark(*slot_, ball, 1, toasts_);
        if (r.floorNum >= 20 || boss.def().isFinalBoss) {
            if (isHardMode()) { slot_->hardF20Clears += 1; awardBallCompletionMark(*slot_, ball, 3, toasts_); }
            else { slot_->normalF20Clears += 1; awardBallCompletionMark(*slot_, ball, 2, toasts_); }
            if (!slot_->hardModeUnlocked || !slot_->infiniteModeUnlocked) {
                slot_->hardModeUnlocked = slot_->infiniteModeUnlocked = 1;
                unlockBaseHardItems(*slot_);
                unlockedModes = true;
            }
        }
        evaluateChallenges(*slot_, buildChallengeSnapshot(), toasts_);
    }

    if (isCampaignEnd) {
        recordDailyOutcome(r, true);
        pendingSocket_ = {}; hasLaunchCheckpoint_ = false; launchCheckpoint_ = {};
        if (slot_) {
            slot_->totalRuns += 1;
            summaryCache_ = r; summaryCache_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
            clearActiveRun(*slot_); persistCheckpoint();
        } else { fallbackRun_.phase = static_cast<uint8_t>(RunPhase::RunSummary); summaryCache_ = fallbackRun_; }
        boss.reset();
        setStatus(unlockedModes ? "VICTORY! HARD+INF!" : "CAMPAIGN VICTORY! +%dL", tokens);
        bus.push({EventType::CardCast, 119.0f, 130.0f, 1.5f, tokens, 11});
        return;
    }

    BossStepResult dummyAcc{};
    const RunComputedStats st = computeStats(world);
    ItemActionContext ctx = makeActionCtx(world, boss, dummyAcc, bus, rng, st);
    fireRelicTriggers(data::TriggerKind::OnFloorClear, 119.0f, 150.0f, ctx);
    boss.reset();
    clearBonusRoomState();
    encTargetTimer_ = 0.0f;
    world.clearBalls();
    const cfg::TuningConfig savedTune = world.tuning();
    const int floorInAct = miniActFloorInAct(r.floorNum, isInfiniteMode());
    world.init(data::buildFloorTable(static_cast<data::BiomeId>(r.currentBiomeId), floorInAct,
                                     r.activeFloorVariant, nullptr, r.runSeed, r.floorNum), savedTune);
    world.setBossArenaActive(false);
    tickDurations(data::ItemDuration::OneBoard);
    r.shopRerollsThisFloor = 0;
    r.phase = static_cast<uint8_t>(RunPhase::BetweenShop);
    if (isDailyMode() || isSeededMode()) {
        rng.seed(r.runSeed ^ (static_cast<uint32_t>(r.floorNum) * 0x85EBCA6Bu + 13u));
    }
    rollShopMerchant(rng);
    rollOffers(true, false, rng);
    setStatus(unlockedModes ? "VICTORY! HARD+INF!" : "WIN! +%dC +%dL", bountyCoins, tokens);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, tokens, 0});
    snapshotLaunchCheckpoint();
}

void GameState::handleRunDefeat() {
    pendingSocket_ = {}; hasLaunchCheckpoint_ = false; launchCheckpoint_ = {};
    resetRuntimeCounters();
    if (slot_) {
        ActiveRunSave& r = slot_->run;
        recordDailyOutcome(r, false);
        const int consol = 0;
        slot_->legendaryTokens += consol; r.runLegendEarned += consol; slot_->totalRuns += 1;
        slot_->bestFloor = std::max<int32_t>(slot_->bestFloor, r.floorNum);
        if (isHardMode()) slot_->hardBestFloor = std::max<int32_t>(slot_->hardBestFloor, r.floorNum);
        slot_->maxComboEver = std::max<int32_t>(slot_->maxComboEver, r.runMaxCombo);
        slot_->maxCoinsHeld = std::max<int32_t>(slot_->maxCoinsHeld, r.coins);
        if (isInfiniteMode()) slot_->infiniteBestFloor = std::max<int32_t>(slot_->infiniteBestFloor, r.floorNum);
        evaluateChallenges(*slot_, buildChallengeSnapshot(), toasts_);
        summaryCache_ = r; summaryCache_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
        clearActiveRun(*slot_); persistCheckpoint();
    } else { fallbackRun_.phase = static_cast<uint8_t>(RunPhase::RunSummary); summaryCache_ = fallbackRun_; }
    setStatus("HULL BREACHED! 0 - RUN OVER");
}

}
