#include "core/game_state.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

#include "core/daily_save.h"

namespace core {
namespace {

bool isPrevCalendarDay(uint32_t prevYmd, uint32_t curYmd) {
    if (prevYmd == 0u || curYmd <= prevYmd) return false;
    auto toTm = [](uint32_t ymd) {
        std::tm tm{};
        tm.tm_year = static_cast<int>(ymd / 10000u) - 1900;
        tm.tm_mon = static_cast<int>((ymd / 100u) % 100u) - 1;
        tm.tm_mday = static_cast<int>(ymd % 100u);
        tm.tm_hour = 12;
        return tm;
    };
    std::tm a = toTm(prevYmd);
    std::tm b = toTm(curYmd);
    const std::time_t ta = std::mktime(&a);
    const std::time_t tb = std::mktime(&b);
    if (ta == static_cast<std::time_t>(-1) || tb == static_cast<std::time_t>(-1)) return false;
    const double days = std::difftime(tb, ta) / 86400.0;
    return days >= 0.5 && days <= 1.5;
}

}

float GameState::dailyProgress01() const {
    if (!dailyObjectiveActive_) return 0.0f;
    if (dailySpec_.goalKind == DailyGoalKind::SpeedBoss) {
        return (dailySpec_.timeLimitSec > 0)
            ? std::max(0.0f, std::min(1.0f, dailyTimerSec_ / static_cast<float>(dailySpec_.timeLimitSec)))
            : 0.0f;
    }
    if (dailyGoalTarget_ <= 0) return 0.0f;
    return std::max(0.0f, std::min(1.0f, static_cast<float>(dailyGoalProgress_) / static_cast<float>(dailyGoalTarget_)));
}

void GameState::formatDailyHud(char* line1, size_t n1, char* line2, size_t n2) const {
    if (!line1 || !line2 || n1 == 0 || n2 == 0) return;
    if (!dailyObjectiveActive_) { line1[0] = '\0'; line2[0] = '\0'; return; }
    if (dailySpec_.goalKind == DailyGoalKind::ScoreTarget) {
        std::snprintf(line1, n1, "SCORE RUSH: %d/%d", dailyGoalProgress_, dailyGoalTarget_);
        std::snprintf(line2, n2, "BALLS:%d", static_cast<int>(run().prepBallsLeft));
    } else if (dailySpec_.goalKind == DailyGoalKind::MinionHunt) {
        std::snprintf(line1, n1, "MINIONS: %d/%d", dailyGoalProgress_, dailyGoalTarget_);
        std::snprintf(line2, n2, "%.0fS", std::max(0.0f, dailyTimerSec_));
    } else if (dailySpec_.goalKind == DailyGoalKind::CoinHarvest) {
        std::snprintf(line1, n1, "COINS: %d/%d", dailyGoalProgress_, dailyGoalTarget_);
        std::snprintf(line2, n2, "BALLS:%d", static_cast<int>(run().prepBallsLeft));
    } else {
        std::snprintf(line1, n1, "BOSS BLITZ");
        std::snprintf(line2, n2, "%.1fS", std::max(0.0f, dailyTimerSec_));
    }
}

void GameState::beginDailyRun(uint32_t ymd, PinballWorld& world, BossSystem& boss,
                              EventBus& bus, Rng& rng) {
    dailySpec_ = dailyChallengeForYmd(ymd);
    beginNewRun(rng, dailySpec_.forcedBall, modeFlagsFromSeedBits(dailySpec_.seed.modeBits), dailySpec_.seed.runSeed);
    ActiveRunSave& r = mutRun();
    r.currentBiomeId = static_cast<uint8_t>(dailySpec_.forcedBiome);
    r.currentMutatorId = static_cast<uint8_t>(dailySpec_.forcedMutator);
    r.activeFloorVariant = 0u;
    r.visitedBiomesMask = static_cast<uint16_t>(1u << r.currentBiomeId);
    r.encounterKind = static_cast<uint8_t>(data::FloorEncounterKind::StandardBoss);
    r.prepBallsLeft = 3;
    r.bossHullHearts = 3;
    r.dread01 = 0.0f;

    dailyObjectiveActive_ = true;
    dailyGoalProgress_ = 0;
    dailyGoalTarget_ = dailySpec_.targetValue;
    dailyTimerSec_ = static_cast<float>(dailySpec_.timeLimitSec);
    dailySpawnTimer_ = 1.6f;
    dailyMortarTimer_ = 4.2f;
    dailyGoalWon_ = false;
    dailyRewardJustEarned_ = false;
    DailyRecord prevRec{};
    dailyStreakSnap_ = readLastDailyRecordRaw(prevRec) ? prevRec.streak : 0;

    prepareFloorLaunch(world, dailySpec_.forcedBiome, dailySpec_.forcedMutator, 1, 0);
    if (dailySpec_.goalKind == DailyGoalKind::SpeedBoss) {
        uint16_t cards[64]{};
        int cc = 0;
        uint16_t relics[64]{};
        int rc = 0;
        for (int i = 0; i < data::kItemCatalogCount; ++i) {
            const auto& d = data::kItemCatalog[i];
            if (!isItemEligibleForRun(slot_, d, false)) continue;
            if (d.kind == data::ItemKind::ActiveCard && cc < 64) cards[cc++] = d.id;
            else if (d.kind == data::ItemKind::PassiveRelic && rc < 64) relics[rc++] = d.id;
        }
        if (cc > 0) grantItem(cards[rng.rangeInt(0, cc - 1)]);
        if (rc > 0) grantItem(relics[rng.rangeInt(0, rc - 1)]);
        r.phase = static_cast<uint8_t>(RunPhase::BossBattle);
        r.activeBossId = static_cast<uint8_t>(dailySpec_.forcedBoss);
        r.bossHullHearts = std::max<int32_t>(3, computeStats(world).maxHullHearts);
        r.prepBallsLeft = r.bossHullHearts;
        const SynergyCounts syn = synergies();
        const bool oneHit = (syn.kinetic >= 4) ||
            (r.starterBallId == static_cast<uint8_t>(data::StarterBallId::Ironclad));
        boss.startEncounter(dailySpec_.forcedBoss, 1, false, oneHit, false);
        world.setBossArenaActive(true, &bus);
        setStatus("BOSS BLITZ: %dS!", dailySpec_.timeLimitSec);
    } else if (dailySpec_.goalKind == DailyGoalKind::MinionHunt) {
        r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
        boss.startEncounterSwarm();
        boss.spawnEncounterMinion(68.0f, 148.0f, 46.0f, 24.0f);
        boss.spawnEncounterMinion(119.0f, 128.0f, -40.0f, 28.0f);
        boss.spawnEncounterMinion(170.0f, 148.0f, -46.0f, 24.0f);
        setStatus("DAILY: DESTROY %d MINIONS!", dailyGoalTarget_);
    } else {
        r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
        boss.reset();
        setStatus("DAILY: %s", dailySpec_.title);
    }
    bus.push({EventType::CardCast, 119.0f, 140.0f, 1.15f, 0, 11});
    snapshotLaunchCheckpoint();
}

void GameState::finishDailyObjective(bool won, PinballWorld& world, BossSystem& boss, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    const uint32_t ymd = currentLocalYmd();
    DailyRecord prevRec{};
    const bool hadPrev = readLastDailyRecordRaw(prevRec);
    DailyRecord rec{};
    loadDailyRecord(ymd, rec);
    rec.ymd = ymd;
    rec.goalKind = static_cast<uint8_t>(dailySpec_.goalKind);
    rec.attempts += 1;
    if (dailyGoalProgress_ > rec.bestGoalValue) rec.bestGoalValue = dailyGoalProgress_;
    if (r.floorNum > rec.bestFloor) rec.bestFloor = r.floorNum;
    if (r.runBossDamage > rec.bestBossDmg) rec.bestBossDmg = r.runBossDamage;

    const bool alreadyDone = (rec.goalCompleted != 0u);
    dailyRewardJustEarned_ = false;
    if (won) {
        rec.goalCompleted = 1u;
        rec.cleared = 1u;
        if (!alreadyDone) {
            if (hadPrev && prevRec.goalCompleted != 0u && prevRec.ymd == ymd) {
                rec.streak = std::max<int32_t>(1, prevRec.streak);
            } else if (hadPrev && prevRec.goalCompleted != 0u && isPrevCalendarDay(prevRec.ymd, ymd)) {
                rec.streak = std::max<int32_t>(1, prevRec.streak) + 1;
            } else {
                rec.streak = 1;
            }
            if (slot_) {
                slot_->legendaryTokens += 5;
                slot_->v3.dailyGoalsCleared += 1;
            }
            r.runLegendEarned += 5;
            dailyRewardJustEarned_ = true;
        }
    }
    saveDailyRecord(rec);
    dailyStreakSnap_ = rec.streak;
    dailyGoalWon_ = won;
    dailyObjectiveActive_ = false;

    world.setBossArenaActive(false);
    boss.reset();
    pendingSocket_ = {};
    hasLaunchCheckpoint_ = false;
    launchCheckpoint_ = {};
    clearBonusRoomState();
    if (slot_) {
        slot_->totalRuns += 1;
        summaryCache_ = r;
        summaryCache_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
        clearActiveRun(*slot_);
        persistCheckpoint();
    } else {
        fallbackRun_.phase = static_cast<uint8_t>(RunPhase::RunSummary);
        summaryCache_ = fallbackRun_;
    }
    if (won) {
        setStatus(dailyRewardJustEarned_ ? "DAILY COMPLETE! +5 TOKENS" : "DAILY COMPLETE!");
        bus.push({EventType::CardCast, 119.0f, 136.0f, 1.4f, 5, 11});
    } else {
        setStatus("DAILY OVER: %d/%d", dailyGoalProgress_, dailyGoalTarget_);
    }
}

data::FloorEncounterKind GameState::activeEncounterKind() const {
    return static_cast<data::FloorEncounterKind>(run().encounterKind);
}

bool GameState::isNonBossEncounterActive() const {
    if (freePlayActive_ || phase() != RunPhase::BossBattle) return false;
    const auto k = activeEncounterKind();
    return k == data::FloorEncounterKind::SurvivalGauntlet ||
           k == data::FloorEncounterKind::VaultHeist ||
           k == data::FloorEncounterKind::MinionSiege;
}

float GameState::encounterProgress01() const {
    const auto k = activeEncounterKind();
    if (k == data::FloorEncounterKind::SurvivalGauntlet) {
        return std::max(0.0f, std::min(1.0f, encTimerSec_ / 45.0f));
    }
    if (k == data::FloorEncounterKind::MinionSiege) {
        return (encMinionsGoal_ > 0)
            ? std::max(0.0f, std::min(1.0f, static_cast<float>(encMinionsDone_) / static_cast<float>(encMinionsGoal_)))
            : 0.0f;
    }
    if (k == data::FloorEncounterKind::VaultHeist) {
        return std::max(0.0f, std::min(1.0f, static_cast<float>(vaultPinStep_) / 3.0f));
    }
    return 0.0f;
}

void GameState::formatEncounterHud(char* line1, size_t n1, char* line2, size_t n2) const {
    if (!line1 || !line2 || n1 == 0 || n2 == 0) return;
    const auto k = activeEncounterKind();
    if (k == data::FloorEncounterKind::SurvivalGauntlet) {
        std::snprintf(line1, n1, "DREAD GAUNTLET");
        std::snprintf(line2, n2, "%.1fS", std::max(0.0f, encTimerSec_));
    } else if (k == data::FloorEncounterKind::MinionSiege) {
        std::snprintf(line1, n1, "SWARM GALLERY");
        std::snprintf(line2, n2, "%d/%d", encMinionsDone_, encMinionsGoal_);
    } else if (k == data::FloorEncounterKind::VaultHeist) {
        std::snprintf(line1, n1, "CRACK THE LOCK");
        std::snprintf(line2, n2, "PIN %d/3", std::min(3, vaultPinStep_ + 1));
    } else {
        line1[0] = '\0'; line2[0] = '\0';
    }
}

const char* GameState::freePlayBoardTitle() const {
    if (freePlayIsCustom_ && freePlayCustomName_[0] != '\0') return freePlayCustomName_;
    return data::biomeName(static_cast<data::BiomeId>(freePlayRun_.currentBiomeId));
}

void GameState::beginFreePlay(Rng& rng, data::BiomeId biome, data::StarterBallId ballId,
                              PinballWorld& world, BossSystem& boss) {
    (void)rng;
    freePlayActive_ = true;
    freePlayIsCustom_ = false;
    freePlayCustomName_[0] = '\0';
    freePlayGameOver_ = false;
    freePlayNewRecord_ = false;
    freePlayScore_ = 0;
    freePlayRun_ = ActiveRunSave{};
    freePlayRun_.active = 1;
    freePlayRun_.phase = static_cast<uint8_t>(RunPhase::FreePlay);
    freePlayRun_.modeFlags = 0x4u;
    freePlayRun_.starterBallId = static_cast<uint8_t>(ballId);
    freePlayRun_.currentBiomeId = static_cast<uint8_t>(biome);
    freePlayRun_.prepBallsLeft = 3;
    freePlayRun_.floorNum = 1;
    pendingSocket_ = {};
    resetRuntimeCounters();
    boss.reset();
    const cfg::TuningConfig saved = world.tuning();
    world.init(data::getTableForBiome(biome), saved);
    world.setBossArenaActive(false);
    world.spawnBallInShooter(primaryBallType());
    const int kbMax = std::min(3, 1 + shopKickbackLevel() + computeStats(world).bonusKickbackLevels);
    world.setMaxKickbackCharges(kbMax);
    world.refillKickbackCharges();
    setStatus("FREE PLAY: %s", data::biomeShortName(biome));
}

void GameState::beginCustomFreePlay(Rng& rng, const data::CustomTableSpec& spec, data::StarterBallId ballId,
                                    PinballWorld& world, BossSystem& boss) {
    (void)rng;
    freePlayActive_ = true;
    freePlayIsCustom_ = true;
    data::sanitizeCustomTableName(spec.name, freePlayCustomName_);
    freePlayGameOver_ = false;
    freePlayNewRecord_ = false;
    freePlayScore_ = 0;
    freePlayRun_ = ActiveRunSave{};
    freePlayRun_.active = 1;
    freePlayRun_.phase = static_cast<uint8_t>(RunPhase::FreePlay);
    freePlayRun_.modeFlags = 0x4u;
    freePlayRun_.starterBallId = static_cast<uint8_t>(ballId);
    freePlayRun_.currentBiomeId = (spec.biomeId < static_cast<uint8_t>(data::BiomeId::Count)) ? spec.biomeId : 0u;
    freePlayRun_.prepBallsLeft = 3;
    freePlayRun_.floorNum = 1;
    pendingSocket_ = {};
    resetRuntimeCounters();
    boss.reset();
    const cfg::TuningConfig saved = world.tuning();
    world.init(data::buildCustomTableDef(spec), saved);
    world.setBossArenaActive(false);
    world.spawnBallInShooter(primaryBallType());
    const int kbMax = std::min(3, 1 + shopKickbackLevel() + computeStats(world).bonusKickbackLevels);
    world.setMaxKickbackCharges(kbMax);
    world.refillKickbackCharges();
    setStatus("CUSTOM: %s", freePlayCustomName_);
}

void GameState::exitFreePlay() {
    freePlayActive_ = false;
    freePlayIsCustom_ = false;
    freePlayCustomName_[0] = '\0';
    freePlayGameOver_ = false;
    freePlayNewRecord_ = false;
    freePlayScore_ = 0;
    freePlayRun_ = {};
    resetRuntimeCounters();
}

void GameState::stepFreePlay(PinballWorld& world, EventBus& bus, Rng& rng) {
    (void)rng;
    processFreePlayEvents(world, bus);
    if (world.activeBallCount() == 0 && !world.isBallSaveRescuing() && !freePlayGameOver_) {
        freePlayRun_.prepBallsLeft = std::max<int32_t>(0, freePlayRun_.prepBallsLeft - 1);
        if (freePlayRun_.prepBallsLeft > 0) {
            world.spawnBallInShooter(primaryBallType());
            world.setKickbackArmed(true);
            setStatus("BALLS LEFT: %d", static_cast<int>(freePlayRun_.prepBallsLeft));
        } else {
            freePlayGameOver_ = true;
            if (slot_ && !freePlayIsCustom_) {
                const auto biome = static_cast<data::BiomeId>(freePlayRun_.currentBiomeId);
                freePlayNewRecord_ = recordFreePlayHighScore(*slot_, biome, freePlayScore_);
                saveSaveSlot(slotIndex_, *slot_);
            }
            setStatus(freePlayNewRecord_ ? "NEW HIGH SCORE!" : "GAME OVER");
        }
    }
}

void GameState::enterFloorEncounter(PinballWorld& world, BossSystem& boss, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    pendingSocket_ = {};
    clearBonusRoomState();
    const int kbMax = std::min(3, 1 + shopKickbackLevel() + computeStats(world).bonusKickbackLevels);
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const auto kind = static_cast<data::FloorEncounterKind>(r.encounterKind);
    const cfg::TuningConfig saved = world.tuning();
    if (kind == data::FloorEncounterKind::SurvivalGauntlet) {
        world.init(data::buildGauntletTable(), saved);
    } else if (kind == data::FloorEncounterKind::VaultHeist) {
        world.init(data::buildVaultLockTable(), saved);
    } else {
        world.init(data::buildSiegeArenaTable(), saved);
    }
    world.setBossArenaActive(false);
    world.setMultiballExtraCount((starter.gimmick == data::BallGimmick::ClusterFiveBall) ? 4 : 2);
    world.clearBalls();
    world.spawnBallInShooter(primaryBallType());
    world.setMaxKickbackCharges(kbMax);
    world.refillKickbackCharges();
    world.addBallSaveTime(4.0f);
    twinCompanionSpawned_ = false;
    r.dread01 = 0.0f;
    r.bossHullHearts = computeStats(world).maxHullHearts;
    r.prepBallsLeft = r.bossHullHearts;
    r.phase = static_cast<uint8_t>(RunPhase::BossBattle);
    encSpawnTimer_ = 1.2f; encMortarTimer_ = 4.5f; encTargetTimer_ = 4.5f;
    encRampsDone_ = encDropsDone_ = encBumpersDone_ = encMinionsDone_ = 0;

    if (kind == data::FloorEncounterKind::SurvivalGauntlet) {
        encTimerSec_ = 45.0f;
        boss.startEncounterSwarm();
        boss.spawnEncounterMinion(72.0f, 165.0f, 44.0f, 24.0f);
        bonusTargets_[0] = { true, 119.0f, 134.0f, 0.0f, 12.0f, 1, 1 };
        setStatus("DREAD GAUNTLET: SURVIVE 45S!");
    } else if (kind == data::FloorEncounterKind::VaultHeist) {
        vaultRoomActive_ = true;
        vaultRoomIsEncounter_ = true;
        vaultPinStep_ = 0;
        for (int i = 0; i < 3; ++i) {
            vaultPinFlash_[i] = 0.0f;
            vaultPinWrongTimer_[i] = 0.0f;
        }
        boss.reset();
        setStatus("CRACK THE LOCK: HIT PIN 1!");
    } else {
        encMinionsGoal_ = 12 + (r.floorNum / 2);
        encTargetTimer_ = 5.5f;
        boss.startEncounterSwarm();
        boss.spawnEncounterMinion(68.0f, 146.0f, 48.0f, 22.0f);
        boss.spawnEncounterMinion(119.0f, 126.0f, -42.0f, 28.0f);
        boss.spawnEncounterMinion(172.0f, 146.0f, -48.0f, 22.0f);
        bonusTargets_[0] = { true, 66.0f, 84.0f, 34.0f, 11.5f, 1, 1 };
        bonusTargets_[1] = { true, 172.0f, 108.0f, -34.0f, 11.5f, 1, 1 };
        setStatus("SWARM GALLERY: CLEAR %d!", encMinionsGoal_);
    }
    bus.push({EventType::CardCast, 119.0f, 140.0f, 1.15f, 0, 11});
    snapshotLaunchCheckpoint();
}

void GameState::debugJumpToBoss(PinballWorld& world, BossSystem& boss, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    if ((r.floorNum % 4) != 0) r.floorNum = ((r.floorNum - 1) / 4 + 1) * 4;
    enterBossBattle(world, boss, false, bus);
}

void GameState::debugJumpToFinalBoss(bool hardMode, PinballWorld& world, BossSystem& boss,
                                     const cfg::TuningConfig& baseTuning, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    pendingSocket_ = {}; r.active = 1; r.floorNum = 20;
    r.currentBiomeId = static_cast<uint8_t>(data::BiomeId::CosmicCore); r.activeFloorVariant = 0;
    if (hardMode) r.modeFlags |= 0x1u; else r.modeFlags &= ~0x1u;
    r.prepBallsLeft = 0; r.dread01 = 0.0f;
    world.init(data::getTableForBiome(data::BiomeId::CosmicCore), baseTuning);
    world.applyTuning(effectiveTuning(baseTuning, world));
    enterBossBattle(world, boss, false, bus);
}

void GameState::debugJumpToBiome(data::BiomeId biome, PinballWorld& world, BossSystem& boss,
                                 const cfg::TuningConfig& baseTuning, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    pendingSocket_ = {}; r.active = 1; r.currentBiomeId = static_cast<uint8_t>(biome); r.activeFloorVariant = 0;
    r.visitedBiomesMask |= static_cast<uint16_t>(1u << static_cast<int>(biome));
    if (biome == data::BiomeId::CosmicCore) r.floorNum = 17;
    r.encounterKind = static_cast<uint8_t>(data::FloorEncounterKind::StandardBoss);
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    r.prepBallsLeft = 3; r.dread01 = 0.0f;
    boss.reset();
    world.init(data::getTableForBiome(biome), baseTuning);
    world.applyTuning(effectiveTuning(baseTuning, world));
    world.spawnBallInShooter(primaryBallType());
    const int kbMax = std::min(3, 1 + shopKickbackLevel() + computeStats(world).bonusKickbackLevels);
    world.setMaxKickbackCharges(kbMax);
    world.refillKickbackCharges(); twinCompanionSpawned_ = false;
    setStatus("WARP: %s", data::biomeShortName(biome));
    bus.push({EventType::PortalEntered, 119.0f, 160.0f, 1.2f, static_cast<int>(biome), 3});
    snapshotLaunchCheckpoint();
}

}
