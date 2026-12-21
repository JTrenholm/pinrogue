#include "core/game_state.h"

#include <algorithm>
#include <cstdio>

namespace core {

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
        const float r01 = (encRampsGoal_ > 0) ? std::min(1.0f, static_cast<float>(encRampsDone_) / encRampsGoal_) : 1.0f;
        const float d01 = (encDropsGoal_ > 0) ? std::min(1.0f, static_cast<float>(encDropsDone_) / encDropsGoal_) : 1.0f;
        const float b01 = (encBumpersGoal_ > 0) ? std::min(1.0f, static_cast<float>(encBumpersDone_) / encBumpersGoal_) : 1.0f;
        return (r01 + d01 + b01) / 3.0f;
    }
    return 0.0f;
}

void GameState::formatEncounterHud(char* line1, size_t n1, char* line2, size_t n2) const {
    if (!line1 || !line2 || n1 == 0 || n2 == 0) return;
    const auto k = activeEncounterKind();
    if (k == data::FloorEncounterKind::SurvivalGauntlet) {
        std::snprintf(line1, n1, "SURVIVAL GAUNTLET");
        std::snprintf(line2, n2, "%.1fS", std::max(0.0f, encTimerSec_));
    } else if (k == data::FloorEncounterKind::MinionSiege) {
        std::snprintf(line1, n1, "MINION SIEGE");
        std::snprintf(line2, n2, "%d/%d", encMinionsDone_, encMinionsGoal_);
    } else if (k == data::FloorEncounterKind::VaultHeist) {
        std::snprintf(line1, n1, "R:%d/%d D:%d/%d B:%d/%d",
                      std::min(encRampsDone_, encRampsGoal_), encRampsGoal_,
                      std::min(encDropsDone_, encDropsGoal_), encDropsGoal_,
                      std::min(encBumpersDone_, encBumpersGoal_), encBumpersGoal_);
        std::snprintf(line2, n2, "VAULT");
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
    world.setBossArenaActive(false);
    ActiveRunSave& r = mutRun();
    pendingSocket_ = {};
    world.clearBalls();
    world.spawnBallInShooter(primaryBallType());
    const int kbMax = std::min(3, 1 + shopKickbackLevel() + computeStats(world).bonusKickbackLevels);
    world.setMaxKickbackCharges(kbMax);
    world.refillKickbackCharges();
    twinCompanionSpawned_ = false;
    r.dread01 = 0.0f;
    r.bossHullHearts = computeStats(world).maxHullHearts;
    r.prepBallsLeft = r.bossHullHearts;
    r.phase = static_cast<uint8_t>(RunPhase::BossBattle);
    encSpawnTimer_ = 1.2f; encMortarTimer_ = 4.5f;
    encRampsDone_ = encDropsDone_ = encBumpersDone_ = encMinionsDone_ = 0;

    const auto kind = static_cast<data::FloorEncounterKind>(r.encounterKind);
    if (kind == data::FloorEncounterKind::SurvivalGauntlet) {
        encTimerSec_ = 45.0f; boss.startEncounterSwarm();
        boss.spawnEncounterMinion(72.0f, 165.0f, 44.0f, 24.0f);
        setStatus("SURVIVE 45S!");
    } else if (kind == data::FloorEncounterKind::VaultHeist) {
        encRampsGoal_ = 2 + ((r.floorNum >= 9) ? 1 : 0);
        encDropsGoal_ = 1 + ((r.floorNum >= 11) ? 1 : 0);
        encBumpersGoal_ = 8 + (r.floorNum / 2);
        boss.reset();
        setStatus("VAULT HEIST! HIT GOALS!");
    } else {
        encMinionsGoal_ = 12 + (r.floorNum / 2);
        boss.startEncounterSwarm();
        boss.spawnEncounterMinion(68.0f, 150.0f, 48.0f, 22.0f);
        boss.spawnEncounterMinion(119.0f, 130.0f, -42.0f, 28.0f);
        boss.spawnEncounterMinion(172.0f, 150.0f, -48.0f, 22.0f);
        setStatus("SIEGE: KILL %d MINIONS!", encMinionsGoal_);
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
