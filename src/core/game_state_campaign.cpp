#include "core/game_state.h"

#include <algorithm>
#include <cmath>

namespace core {

void GameState::rollRouletteOptions(Rng& rng) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const int count = data::kFloorMutatorCount;
    const int a = rng.rangeInt(0, count - 1);
    int b = rng.rangeInt(0, count - 2);
    if (b >= a) ++b;
    r.nextOptionA = static_cast<uint8_t>(a);
    r.nextOptionB = static_cast<uint8_t>(b);

    const int nextFloor = static_cast<int>(r.floorNum) + 1;
    const int floorInAct = ((nextFloor - 1) % 4) + 1;
    if (floorInAct >= 2) {
        r.nextBiomeA = r.nextBiomeB = r.currentBiomeId;
        const uint8_t kindA = static_cast<uint8_t>(rng.rangeInt(0, 3));
        const uint8_t kindB = static_cast<uint8_t>((kindA + rng.rangeInt(1, 3)) & 3);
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

void GameState::enterBoardRoulette(EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::BetweenShop) return;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    rollRouletteOptions(rng);
    r.phase = static_cast<uint8_t>(RunPhase::BoardRoulette);
    setStatus("PICK BOARD (5L) OR SPIN!");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    snapshotLaunchCheckpoint();
}

bool GameState::applyRouletteChoice(int optIdx, bool isFreeSpin, PinballWorld& world, EventBus& bus) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r.currentMutatorId = (optIdx == 0) ? r.nextOptionA : r.nextOptionB;
    r.currentBiomeId = (optIdx == 0) ? r.nextBiomeA : r.nextBiomeB;
    r.activeFloorVariant = (optIdx == 0) ? r.nextVariantA : r.nextVariantB;
    r.visitedBiomesMask |= static_cast<uint16_t>(1u << r.currentBiomeId);
    r.floorNum += 1;
    r.prepBallsLeft = 3;
    r.bossHullHearts = 3;
    r.dread01 = 0.0f;
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    const auto biome = static_cast<data::BiomeId>(r.currentBiomeId);
    prepareFloorLaunch(world, biome, static_cast<data::FloorMutatorId>(r.currentMutatorId),
                       r.floorNum, r.activeFloorVariant);
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    setStatus(isFreeSpin ? "SPUN F%d %s:%s" : "F%d %s:%s", r.floorNum, data::biomeShortName(biome), mut.name);
    bus.push({EventType::CardCast, 119.0f, 180.0f, 1.1f, 0, static_cast<uint8_t>(isFreeSpin ? 1 : 0)});
    snapshotLaunchCheckpoint();
    return true;
}

bool GameState::pickRouletteOption(int optIdx, PinballWorld& world, EventBus& bus, Rng& rng) {
    (void)rng;
    if (phase() != RunPhase::BoardRoulette || !slot_ || slot_->legendaryTokens < 5) return false;
    slot_->legendaryTokens -= 5;
    return applyRouletteChoice(optIdx, false, world, bus);
}

void GameState::spinFreeRoulette(PinballWorld& world, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::BoardRoulette) return;
    applyRouletteChoice(rng.chance(0.5f) ? 0 : 1, true, world, bus);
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
    if (slot_) slot_->totalSacrifices += 1;
    checkChallengesAndPersist();
    const int keepCombo = world.comboCount() / 2;
    world.sacrificeActiveBalls(bus);
    if (keepCombo > 0) world.addCombo(keepCombo, 6.0f);
    const int bonusXp = 18 + 6 * static_cast<int>(r.floorNum);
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

void GameState::completeBossVictory(BossSystem& boss, EventBus& bus, Rng& rng) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const SynergyCounts syn = synergies();
    int tokens = boss.def().rewardLegendTokens + (r.xp / 25) + (r.coins / 15);
    if (syn.greed >= 4) tokens = static_cast<int>(std::lround(static_cast<float>(tokens) * 1.35f));
    const int shards = boss.def().rewardCosmicShards;
    r.xp = 0;
    r.runLegendEarned += tokens;

    bool unlockedModes = false;
    const bool isCampaignEnd = (r.floorNum == 20 && boss.def().isFinalBoss && !isInfiniteMode());
    if (slot_) {
        slot_->legendaryTokens += tokens; slot_->cosmicShards += shards; slot_->bossesDefeated += 1;
        slot_->bestFloor = std::max<int32_t>(slot_->bestFloor, r.floorNum + 1);
        slot_->maxComboEver = std::max<int32_t>(slot_->maxComboEver, r.runMaxCombo);
        slot_->maxCoinsHeld = std::max<int32_t>(slot_->maxCoinsHeld, r.coins);
        if (isInfiniteMode()) slot_->infiniteBestFloor = std::max<int32_t>(slot_->infiniteBestFloor, r.floorNum + 1);
        const int fightSec = std::max(1, static_cast<int>(std::ceil(bossFightSec_)));
        if (slot_->fastestBossSec == 0 || fightSec < slot_->fastestBossSec) slot_->fastestBossSec = fightSec;
        if (r.runBossFlawless && r.bossHullHearts >= 3) slot_->flawlessBosses += 1;
        if ((r.floorNum % 4) == 0 || boss.def().isMegaBoss || boss.def().isFinalBoss) {
            slot_->clearedBiomesMask |= static_cast<uint16_t>(1u << r.currentBiomeId);
        }
        const auto ball = static_cast<data::StarterBallId>(r.starterBallId);
        if (r.floorNum >= 8) awardBallCompletionMark(*slot_, ball, 0, toasts_);
        if (r.floorNum >= 16) awardBallCompletionMark(*slot_, ball, 1, toasts_);
        if (r.floorNum >= 20 || boss.def().isFinalBoss) {
            if (isHardMode()) { slot_->hardF20Clears += 1; awardBallCompletionMark(*slot_, ball, 3, toasts_); }
            else { slot_->normalF20Clears += 1; awardBallCompletionMark(*slot_, ball, 2, toasts_); }
            if (!slot_->hardModeUnlocked || !slot_->infiniteModeUnlocked) {
                slot_->hardModeUnlocked = slot_->infiniteModeUnlocked = 1;
                unlockedModes = true;
            }
        }
        evaluateChallenges(*slot_, buildChallengeSnapshot(), toasts_);
    }

    if (isCampaignEnd) {
        pendingSocket_ = {}; hasLaunchCheckpoint_ = false; launchCheckpoint_ = {};
        if (slot_) {
            slot_->totalRuns += 1;
            summaryCache_ = r; summaryCache_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
            clearActiveRun(*slot_); persistCheckpoint();
        } else {
            fallbackRun_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
            summaryCache_ = fallbackRun_;
        }
        setStatus(unlockedModes ? "VICTORY! HARD+INF UNLOCKED!" : "CAMPAIGN VICTORY! +%d LEG!", tokens);
        bus.push({EventType::CardCast, 119.0f, 130.0f, 1.5f, tokens, 2});
        return;
    }

    tickDurations(data::ItemDuration::OneBoard);
    r.phase = static_cast<uint8_t>(RunPhase::BetweenShop);
    rollOffers(true, false, rng);
    setStatus(unlockedModes ? "VICTORY! HARD+INF UNLOCKED!" : "VICTORY! +%d LEGEND TOKENS", tokens);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, tokens, 0});
    snapshotLaunchCheckpoint();
}

void GameState::handleRunDefeat() {
    pendingSocket_ = {}; hasLaunchCheckpoint_ = false; launchCheckpoint_ = {};
    if (slot_) {
        ActiveRunSave& r = slot_->run;
        const int consol = std::max<int>(0, static_cast<int>(r.runBossDamage) / 100);
        slot_->legendaryTokens += consol; r.runLegendEarned += consol; slot_->totalRuns += 1;
        slot_->bestFloor = std::max<int32_t>(slot_->bestFloor, r.floorNum);
        slot_->maxComboEver = std::max<int32_t>(slot_->maxComboEver, r.runMaxCombo);
        slot_->maxCoinsHeld = std::max<int32_t>(slot_->maxCoinsHeld, r.coins);
        if (isInfiniteMode()) slot_->infiniteBestFloor = std::max<int32_t>(slot_->infiniteBestFloor, r.floorNum);
        evaluateChallenges(*slot_, buildChallengeSnapshot(), toasts_);
        summaryCache_ = r; summaryCache_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
        clearActiveRun(*slot_); persistCheckpoint();
    } else {
        fallbackRun_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
        summaryCache_ = fallbackRun_;
    }
    setStatus("HULL BREACHED! 0/3 - RUN OVER");
}

} // namespace core