#include "core/game_state.h"

#include <algorithm>
#include "core/seed_codec.h"
#include <cmath>
#include <cstdarg>
#include <cstdio>

namespace core {
namespace {

void tallyArchetype(SynergyCounts& sc, data::Archetype arch) {
    if (arch == data::Archetype::Kinetic) ++sc.kinetic;
    else if (arch == data::Archetype::Swarm) ++sc.swarm;
    else if (arch == data::Archetype::Volt) ++sc.volt;
    else if (arch == data::Archetype::Greed) ++sc.greed;
}

}

const char* GameState::bossArenaStyleLabel(data::BossArenaStyle style) {
    switch (style) {
        case data::BossArenaStyle::OuterBumpers: return "OUTER BUMPERS";
        case data::BossArenaStyle::GearArena:    return "GEAR PIT";
        case data::BossArenaStyle::GrandArena:   return "GRAND ARENA";
        default:                                 return "OPEN ARENA";
    }
}

int GameState::miniActFloorInAct(int floorNum, bool isInfinite) {
    if (!isInfinite && floorNum >= 17 && floorNum <= 20) return floorNum - 16;
    return ((std::max(1, floorNum) - 1) % 2) + 1;
}

void GameState::bindSlot(SaveSlot* slot, int slotIndex) {
    if (slot != slot_ || slotIndex != slotIndex_) {
        exitFreePlay();
        summaryCache_ = {};
        launchCheckpoint_ = {};
        hasLaunchCheckpoint_ = false;
        pendingSocket_ = {};
        saveDirty_ = false;
        toasts_.clear();
        fallbackRun_ = {};
        fallbackSocketUpMask_ = 0u;
        fallbackRelicUpMask_ = 0u;
        for (int i = 0; i < kMaxOfferSlots; ++i) offers_[i] = {};
        cardShards_ = voltHitCounter_ = voltCoreHitCounter_ = goldMintCounter_ = hiveQueenCounter_ = 0;
        runBossKillsForVampire_ = 0;
        runHardBossWith3Curses_ = 0;
        freeShopPickAvailable_ = false;
        encTimerSec_ = encSpawnTimer_ = encMortarTimer_ = encTargetTimer_ = 0.0f;
        encRampsDone_ = encRampsGoal_ = encDropsDone_ = encDropsGoal_ = 0;
        encBumpersDone_ = encBumpersGoal_ = encMinionsDone_ = encMinionsGoal_ = 0;
        resetRuntimeCounters();
        setStatus("");
    }
    slot_ = slot;
    slotIndex_ = slotIndex;
}

void GameState::setStatus(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(statusLine_, sizeof(statusLine_), fmt, args);
    va_end(args);
}

ActiveRunSave& GameState::mutRun() {
    if (freePlayActive_) return freePlayRun_;
    return slot_ ? slot_->run : fallbackRun_;
}

RunPhase GameState::phase() const {
    return static_cast<RunPhase>(run().phase);
}

bool GameState::isPlayablePhase() const {
    if (freePlayActive_) return !freePlayGameOver_;
    const RunPhase p = phase();
    return p == RunPhase::PrepBalls || p == RunPhase::BossBattle;
}

const ActiveRunSave& GameState::run() const {
    if (freePlayActive_) return freePlayRun_;
    if (!slot_) return fallbackRun_;
    if (static_cast<RunPhase>(slot_->run.phase) == RunPhase::RunSummary ||
        (!slot_->run.active && summaryCache_.floorNum > 0 &&
         static_cast<RunPhase>(summaryCache_.phase) == RunPhase::RunSummary)) {
        return summaryCache_;
    }
    return slot_->run;
}

const PrepLootDrone& GameState::prepDrone(int i) const {
    static const PrepLootDrone kEmpty{};
    return (i >= 0 && i < kMaxPrepDrones) ? prepDrones_[i] : kEmpty;
}

const BonusTarget& GameState::bonusTarget(int i) const {
    static const BonusTarget kEmpty{};
    return (i >= 0 && i < kMaxBonusTargets) ? bonusTargets_[i] : kEmpty;
}

void GameState::clearBonusRoomState() {
    secretPortalOpen_ = false;
    secretPortalTimer_ = 0.0f;
    bonusRoomKind_ = BonusRoomKind::None;
    bonusRoomTimer_ = 0.0f;
    bonusCoinsEarned_ = 0;
    bonusXpEarned_ = 0;
    for (int i = 0; i < kMaxBonusTargets; ++i) bonusTargets_[i] = BonusTarget{};
    for (int i = 0; i < cfg::kMaxBalls; ++i) bonusHitCd_[i] = 0.0f;
    vaultRoomActive_ = false;
    vaultRoomIsEncounter_ = false;
    vaultPinStep_ = 0;
    for (int i = 0; i < 3; ++i) {
        vaultPinFlash_[i] = 0.0f;
        vaultPinWrongTimer_[i] = 0.0f;
    }
}

data::TablePieceKind GameState::socketPiece(int i) const {
    if (i < 0 || i >= cfg::kMaxSockets) return data::TablePieceKind::None;
    return static_cast<data::TablePieceKind>(run().socketPieces[i]);
}

const char* GameState::pendingSocketPieceName() const {
    if (!pendingSocket_.active) return "";
    const data::ItemDef* def = data::findItemById(pendingSocket_.itemId);
    return def ? def->name : "";
}

BallType GameState::primaryBallType() const {
    const auto id = static_cast<data::StarterBallId>(run().starterBallId);
    const uint8_t vis = data::getStarterBallDef(id).visualBallType;
    return (vis <= 3) ? static_cast<BallType>(vis) : BallType::Silver;
}

RunComputedStats GameState::computeStats(const PinballWorld& world) const {
    const SynergyCounts syn = synergies();
    return computeRunStats(run(), slot_, world, syn.kinetic, syn.swarm, syn.volt, syn.greed,
                           bulletTimeTimer_, gamblerDmgMult_, gamblerCoinMult_);
}

ItemActionContext GameState::makeActionCtx(PinballWorld& world, BossSystem& boss, BossStepResult& accum,
                                           EventBus& bus, Rng& rng, const RunComputedStats& st) {
    const SynergyCounts syn = synergies();
    const bool isCombat = (phase() == RunPhase::BossBattle) && boss.isActive();
    return ItemActionContext{
        mutRun(), slot_, world, boss, accum, bus, rng, st,
        handCharge01_, socketCooldowns_, socketFlash_, socketCounters_,
        voltTimer_, magnetTimer_, bulletTimeTimer_, floatTimer_, cardPowerBonus01_, overclockActive_,
        lastCastCardId_, warpAnchorUsedFloor_, goldMintCounter_, hiveQueenCounter_,
        ignitionTimer_, ignitionBonusPct_, gravityRailsCd_, overdriveBoardTimer_,
        vampireFlipperHits_, vampireHealUsedFloor_, false,
        syn.swarm, syn.volt, isCombat, statusLine_, sizeof(statusLine_)
    };
}

int GameState::maxHullHearts(const PinballWorld& world) const {
    return computeStats(world).maxHullHearts;
}

void GameState::resetRuntimeCounters() {
    for (int i = 0; i < data::kMaxHandCards; ++i) handCharge01_[i] = 1.0f;
    cardCastCooldown_ = 0.0f;
    cardPowerBonus01_ = 0.0f;
    boardIntroActive_ = false;
    forgeActive_ = false;
    relocatingSockets_ = false;
    relocateFromSocket_ = -1;
    pendingBossAfterDraft_ = false;
    pendingBossEnraged_ = false;
    carryoverExtraBalls_ = 0;
    carryoverOverclock_ = false;
    carryoverMagnetSec_ = carryoverVoltSec_ = carryoverFloatSec_ = 0.0f;
    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        socketCooldowns_[i] = 0.0f; socketFlash_[i] = 0.0f; socketCounters_[i] = 0;
    }
    voltTimer_ = magnetTimer_ = bulletTimeTimer_ = floatTimer_ = 0.0f;
    ignitionTimer_ = ignitionBonusPct_ = gravityRailsCd_ = overdriveBoardTimer_ = 0.0f;
    vampireFlipperHits_ = 0;
    vampireHealUsedFloor_ = false;
    plasmaAoeCd_ = flipProcCd_ = bossHitProcCd_ = 0.0f;
    debtTaxTimer_ = gildedHoldTimer_ = skillChainTimer_ = bossFightSec_ = prepSurvivorDmgBonus_ = 0.0f;
    overclockActive_ = twinCompanionSpawned_ = warpAnchorUsedFloor_ = phantomRescueUsedFloor_ = dreadCriticalWarned_ = false;
    antimatterPhaseReady_ = true;
    prevInPlayfieldBalls_ = 0;
    lastCastCardId_ = 0;
    gamblerGravMult_ = gamblerDmgMult_ = gamblerCoinMult_ = 1.0f;
    rainbowRestDelta_ = 0.0f;
    skillChainStage_ = 0;
    dailyObjectiveActive_ = false;
    dailyGoalProgress_ = 0;
    dailyGoalTarget_ = 0;
    dailyTimerSec_ = 0.0f;
    dailySpawnTimer_ = 0.0f;
    dailyMortarTimer_ = 0.0f;
    dailyGoalWon_ = false;
    dailyRewardJustEarned_ = false;
    clearPrepDrones();
    clearBonusRoomState();
    arenaBannerTimer_ = 0.0f;
    prepActivityTimer_ = 4.0f;
    prepStallWarned_ = false;
    secretPortalUsedFloor_ = false;
    floorPortalRamps_ = 0;
    floorPortalDropBank_ = false;
}

void GameState::persistCheckpoint() {
    if (slot_ && !freePlayActive_) {
        saveSaveSlot(slotIndex_, *slot_);
        saveDirty_ = false;
    }
}

void GameState::flushPendingSave() {
    if (saveDirty_ && slot_ && !freePlayActive_) {
        saveSaveSlot(slotIndex_, *slot_);
        saveDirty_ = false;
    }
}

void GameState::snapshotLaunchCheckpoint() {
    if (freePlayActive_) return;
    launchCheckpoint_ = slot_ ? slot_->run : fallbackRun_;
    hasLaunchCheckpoint_ = (launchCheckpoint_.active != 0);
    persistCheckpoint();
}

bool GameState::saveLaunchCheckpointToSlot() {
    if (!slot_ || freePlayActive_) return false;
    if (hasLaunchCheckpoint_ && launchCheckpoint_.active) slot_->run = launchCheckpoint_;
    saveDirty_ = false;
    return saveSaveSlot(slotIndex_, *slot_);
}

void GameState::abandonRun() {
    exitFreePlay();
    pendingSocket_ = {}; hasLaunchCheckpoint_ = false; launchCheckpoint_ = {}; summaryCache_ = {};
    fallbackSocketUpMask_ = 0u; fallbackRelicUpMask_ = 0u;
    toasts_.clear();
    for (int i = 0; i < kMaxOfferSlots; ++i) offers_[i] = {};
    cardShards_ = voltHitCounter_ = voltCoreHitCounter_ = goldMintCounter_ = hiveQueenCounter_ = 0;
    runBossKillsForVampire_ = 0;
    runHardBossWith3Curses_ = 0;
    freeShopPickAvailable_ = false;
    encTimerSec_ = encSpawnTimer_ = encMortarTimer_ = encTargetTimer_ = 0.0f;
    encRampsDone_ = encRampsGoal_ = encDropsDone_ = encDropsGoal_ = 0;
    encBumpersDone_ = encBumpersGoal_ = encMinionsDone_ = encMinionsGoal_ = 0;
    resetRuntimeCounters();
    if (slot_) { clearActiveRun(*slot_); clearRunUpgradeMasks(*slot_); saveSaveSlot(slotIndex_, *slot_); }
    else fallbackRun_ = {};
}

void GameState::formatActiveSeedCode(char outBuf[16]) const {
    const ActiveRunSave& r = run();
    SeedSpec spec{};
    spec.runSeed = r.runSeed;
    spec.starterBallId = r.starterBallId;
    spec.modeBits = seedModeBitsFromFlags(r.modeFlags);
    formatPnrgSeedCode(spec, outBuf);
}

void GameState::beginNewRun(Rng& rng, data::StarterBallId ballId, uint8_t modeFlags, uint32_t fixedSeed) {
    freePlayActive_ = false;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r = ActiveRunSave{};
    r.active = 1; r.phase = static_cast<uint8_t>(RunPhase::StarterPick);
    r.modeFlags = modeFlags;
    r.starterBallId = static_cast<uint8_t>(ballId);
    uint32_t seed28 = ((fixedSeed != 0u) ? fixedSeed : rng.nextU32()) & 0x0FFFFFFFu;
    if (seed28 == 0u) seed28 = 0x050494Eu;
    r.runSeed = seed28;
    if (fixedSeed != 0u) rng.seed(r.runSeed);
    r.floorNum = 1;
    r.encounterKind = static_cast<uint8_t>(data::encounterKindForFloor(1, r.runSeed));

    data::BiomeId pool[data::kBiomeCount]{};
    int poolCount = 0;
    for (int i = 0; i < data::kBiomeCount; ++i) {
        const auto b = static_cast<data::BiomeId>(i);
        if (data::isStandardActBiome(b)) pool[poolCount++] = b;
    }
    const data::BiomeId startBiome = (poolCount > 0)
        ? pool[rng.rangeInt(0, poolCount - 1)] : data::BiomeId::ArcadeCrypt;
    r.currentBiomeId = static_cast<uint8_t>(startBiome);
    r.visitedBiomesMask = static_cast<uint16_t>(1u << r.currentBiomeId);
    r.nextBiomeA = r.nextBiomeB = r.currentBiomeId;
    const auto& starter = data::getStarterBallDef(ballId);
    r.prepBallsLeft = 3;
    r.bossHullHearts = (starter.gimmick == data::BallGimmick::ChronoSlowDread ||
                        starter.gimmick == data::BallGimmick::JuggernautDreadFury) ? 2 : 3;
    if (starter.gimmick == data::BallGimmick::MerchantCoinPower) {
        r.coins = 40;
    } else if (starter.gimmick == data::BallGimmick::ArchitectStarterPieces) {
        r.socketPieces[0] = static_cast<uint8_t>(data::TablePieceKind::RailBooster);
        r.socketDurations[0] = static_cast<uint8_t>(data::ItemDuration::FullRun);
        r.socketPieces[1] = static_cast<uint8_t>(data::TablePieceKind::XpSiphon);
        r.socketDurations[1] = static_cast<uint8_t>(data::ItemDuration::FullRun);
    }

    summaryCache_ = {}; pendingSocket_ = {};
    fallbackSocketUpMask_ = 0u; fallbackRelicUpMask_ = 0u;
    if (slot_) clearRunUpgradeMasks(*slot_);
    cardShards_ = voltHitCounter_ = voltCoreHitCounter_ = goldMintCounter_ = hiveQueenCounter_ = 0;
    runBossKillsForVampire_ = 0; runHardBossWith3Curses_ = 0; freeShopPickAvailable_ = false;
    resetRuntimeCounters();

    if (starter.gimmick == data::BallGimmick::ObsidianCursedCrit) {
        uint16_t curses[64]{}; int cc = 0;
        const bool isHardInf = ((modeFlags & 0x3u) != 0u);
        for (int i = 0; i < data::kItemCatalogCount && cc < 64; ++i) {
            const auto& d = data::kItemCatalog[i];
            if (d.kind == data::ItemKind::CursedRelic && isItemEligibleForRun(slot_, d, isHardInf)) {
                curses[cc++] = d.id;
            }
        }
        if (cc > 0) grantItem(curses[rng.rangeInt(0, cc - 1)]);
    }

    rollOffers(false, true, rng);
    setStatus("PICK A STARTER ITEM");
    snapshotLaunchCheckpoint();
}

void GameState::resumeFromSave(PinballWorld& world, BossSystem& boss, Rng& rng) {
    boss.reset();
    freePlayActive_ = false;
    summaryCache_ = {};
    if (!slot_ || !slot_->run.active) { beginNewRun(rng); return; }
    launchCheckpoint_ = slot_->run;
    hasLaunchCheckpoint_ = (slot_->run.active != 0);
    const RunPhase p = static_cast<RunPhase>(slot_->run.phase);
    if ((slot_->run.modeFlags & (kModeFlagDaily | kModeFlagSeeded)) != 0u) {
        rng.seed(slot_->run.runSeed ^ (static_cast<uint32_t>(slot_->run.floorNum) * 2654435761u));
    }
    pendingSocket_ = {};
    cardShards_ = voltHitCounter_ = voltCoreHitCounter_ = goldMintCounter_ = hiveQueenCounter_ = 0;
    runBossKillsForVampire_ = 0;
    runHardBossWith3Curses_ = 0;
    freeShopPickAvailable_ = false;
    encTimerSec_ = encSpawnTimer_ = encMortarTimer_ = encTargetTimer_ = 0.0f;
    encRampsDone_ = encRampsGoal_ = encDropsDone_ = encDropsGoal_ = 0;
    encBumpersDone_ = encBumpersGoal_ = encMinionsDone_ = encMinionsGoal_ = 0;
    resetRuntimeCounters();

    if (p == RunPhase::StarterPick) { rollOffers(false, true, rng); setStatus("PICK A STARTER ITEM"); }
    else if (p == RunPhase::LevelUpDraft) {
        pendingBossAfterDraft_ = (slot_->run.prepBallsLeft <= 0 || slot_->run.dread01 >= 0.999f);
        pendingBossEnraged_ = (slot_->run.dread01 >= 0.999f);
        rollOffers(false, false, rng);
        setStatus(pendingBossAfterDraft_ ? "PRE-BOSS XP DRAFT!" : "LEVEL UP DRAFT!");
    }
    else if (p == RunPhase::BetweenShop) { rollShopMerchant(rng); rollOffers(true, false, rng); setStatus("%s", shopMerchantTitle()); }
    else if (p == RunPhase::BoardRoulette) {
        if (slot_->run.nextOptionA == slot_->run.nextOptionB) rollRouletteOptions(rng);
        setStatus("CHOOSE NEXT BOARD");
    } else if (p == RunPhase::BossBattle) {
        prepareFloorLaunch(world, static_cast<data::BiomeId>(slot_->run.currentBiomeId),
                           static_cast<data::FloorMutatorId>(slot_->run.currentMutatorId),
                           slot_->run.floorNum, slot_->run.activeFloorVariant);
        const auto enc = activeEncounterKind();
        if (enc == data::FloorEncounterKind::SurvivalGauntlet ||
            enc == data::FloorEncounterKind::VaultHeist ||
            enc == data::FloorEncounterKind::MinionSiege) {
            EventBus tmp;
            enterFloorEncounter(world, boss, tmp);
        } else {
            const SynergyCounts syn = synergies();
            const bool oneHit = (syn.kinetic >= 4) || (slot_->run.starterBallId == static_cast<uint8_t>(data::StarterBallId::Ironclad));
            boss.startEncounter(static_cast<data::BossId>(slot_->run.activeBossId),
                                slot_->run.floorNum, slot_->run.dread01 >= 1.0f, oneHit, isHardMode());
            world.setBossArenaActive(true);
            setStatus("BOSS: %s", boss.def().name);
        }
    } else {
        slot_->run.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
        prepareFloorLaunch(world, static_cast<data::BiomeId>(slot_->run.currentBiomeId),
                           static_cast<data::FloorMutatorId>(slot_->run.currentMutatorId),
                           slot_->run.floorNum, slot_->run.activeFloorVariant);
        setStatus("HOLD A TO LAUNCH  L/R:FLIP");
    }
}

void GameState::prepareFloorLaunch(PinballWorld& world, data::BiomeId biomeId,
                                   data::FloorMutatorId mutatorId, int floorNum, uint8_t variantSeed) {
    (void)mutatorId;
    const cfg::TuningConfig saved = world.tuning();
    const int floorInAct = miniActFloorInAct(floorNum, isInfiniteMode());
    world.init(data::buildFloorTable(biomeId, floorInAct, variantSeed, nullptr, run().runSeed, floorNum), saved);
    world.setBossArenaActive(false);
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(run().starterBallId));
    world.setMultiballExtraCount((starter.gimmick == data::BallGimmick::ClusterFiveBall) ? 4 : 2);
    world.spawnBallInShooter(primaryBallType());
    const int kbMax = std::min(3, 1 + shopKickbackLevel() + computeStats(world).bonusKickbackLevels);
    world.setMaxKickbackCharges(kbMax);
    world.refillKickbackCharges();
    twinCompanionSpawned_ = false;
    warpAnchorUsedFloor_ = false;
    vampireHealUsedFloor_ = false;
    vampireFlipperHits_ = 0;
    phantomRescueUsedFloor_ = false;
    dreadCriticalWarned_ = false;
    antimatterPhaseReady_ = true;
    prevInPlayfieldBalls_ = 0;
    clearPrepDrones();
    clearBonusRoomState();
    arenaBannerTimer_ = 0.0f;
    prepSurvivorDmgBonus_ = 0.0f;
    prepActivityTimer_ = 4.0f;
    prepStallWarned_ = false;
    secretPortalUsedFloor_ = false;
    floorPortalRamps_ = 0;
    floorPortalDropBank_ = false;
}

void GameState::dismissBoardIntro(EventBus& bus) {
    if (!boardIntroActive_) return;
    boardIntroActive_ = false;
    if (forgeActive_) setStatus("NEW BOARD! FORGE MK II ITEMS");
    else setStatus(relocatingSockets_ ? "MOVE/DEL PIECES OR B:LAUNCH" : "HOLD A TO LAUNCH  L/R:FLIP");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
}

void GameState::recordSynergiesDiscovered() {
    if (!slot_ || freePlayActive_) return;
    const SynergyCounts syn = synergies();
    const int counts[4] = { syn.kinetic, syn.swarm, syn.volt, syn.greed };
    for (int i = 0; i < 4; ++i) {
        if (counts[i] >= 2 && !isSynergyDiscovered(*slot_, i, false)) {
            markSynergyDiscovered(*slot_, i, false);
            saveDirty_ = true;
        }
        if (counts[i] >= 4 && !isSynergyDiscovered(*slot_, i, true)) {
            markSynergyDiscovered(*slot_, i, true);
            saveDirty_ = true;
        }
    }
}

SynergyCounts GameState::synergies() const {
    const ActiveRunSave& r = run();
    SynergyCounts sc{};
    for (int i = 0; i < r.handCardCount; ++i) {
        if (const auto* d = data::findItemById(r.handCardIds[i])) tallyArchetype(sc, d->archetype);
    }
    for (int i = 0; i < r.relicCount; ++i) {
        if (const auto* d = data::findItemById(r.relicIds[i])) tallyArchetype(sc, d->archetype);
    }
    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        const auto pk = static_cast<data::TablePieceKind>(r.socketPieces[i]);
        if (pk == data::TablePieceKind::None) continue;
        if (const auto* d = data::findItemByPieceKind(pk)) tallyArchetype(sc, d->archetype);
    }
    return sc;
}

void GameState::enterBossBattle(PinballWorld& world, BossSystem& boss, bool enragedBarrier, EventBus& bus) {
    ActiveRunSave& r = mutRun();
    pendingSocket_ = {};
    pendingBossAfterDraft_ = false;
    pendingBossEnraged_ = false;
    world.clearBalls();
    world.spawnBallInShooter(primaryBallType());
    twinCompanionSpawned_ = false;
    if (carryoverOverclock_) { overclockActive_ = true; carryoverOverclock_ = false; }
    if (carryoverMagnetSec_ > 0.0f) { magnetTimer_ = std::max(magnetTimer_, carryoverMagnetSec_); carryoverMagnetSec_ = 0.0f; }
    if (carryoverVoltSec_ > 0.0f) { voltTimer_ = std::max(voltTimer_, carryoverVoltSec_); carryoverVoltSec_ = 0.0f; }
    if (carryoverFloatSec_ > 0.0f) { floatTimer_ = std::max(floatTimer_, carryoverFloatSec_); carryoverFloatSec_ = 0.0f; }
    const int savedBalls = enragedBarrier ? std::max<int>(0, static_cast<int>(r.prepBallsLeft)) : 0;
    const int bonusHearts = (savedBalls >= 2) ? 1 : 0;
    const int dmgPct = std::min(3, savedBalls) * 8;
    const int xpCashout = (savedBalls > 0) ? std::min(8, static_cast<int>(r.xp) / 40) : 0;
    const int survivorCoins = savedBalls * 5 + xpCashout;
    prepSurvivorDmgBonus_ = 0.01f * static_cast<float>(dmgPct);
    if (survivorCoins > 0) r.coins += survivorCoins;

    const int kbMax = std::min(3, 1 + shopKickbackLevel() + computeStats(world).bonusKickbackLevels);
    world.setMaxKickbackCharges(kbMax);
    world.refillKickbackCharges();
    const data::BossId bid = data::bossIdForFloorAndBiome(
        r.floorNum, static_cast<data::BiomeId>(r.currentBiomeId), r.runSeed, r.foughtBossesMask);
    r.activeBossId = static_cast<uint8_t>(bid);
    r.encounterKind = static_cast<uint8_t>((r.floorNum >= 20 && (r.floorNum % 20) == 0)
        ? data::FloorEncounterKind::FinalBoss
        : ((r.floorNum % 4 == 0) ? data::FloorEncounterKind::MegaBoss : data::FloorEncounterKind::StandardBoss));
    r.prepBallsLeft = 0;
    r.bossHullHearts = std::min<int32_t>(5, computeStats(world).maxHullHearts + bonusHearts);
    r.runBossFlawless = 1;
    bossFightSec_ = 0.0f;
    r.phase = static_cast<uint8_t>(RunPhase::BossBattle);
    const SynergyCounts syn = synergies();
    const bool oneHit = (syn.kinetic >= 4) ||
        (r.starterBallId == static_cast<uint8_t>(data::StarterBallId::Ironclad));
    boss.startEncounter(bid, r.floorNum, enragedBarrier && savedBalls == 0, oneHit, isHardMode());
    clearPrepDrones();
    clearBonusRoomState();
    arenaBannerTimer_ = 2.8f;
    world.setBossArenaActive(true, &bus);
    if (savedBalls > 0) {
        if (bonusHearts > 0) setStatus("SURVIVED! +%dHULL +%d%%DMG +%dC", bonusHearts, dmgPct, survivorCoins);
        else setStatus("SURVIVED! +%d%%DMG +%dC", dmgPct, survivorCoins);
    } else {
        setStatus("BOSS: %s!", boss.def().name);
    }
    bus.push({EventType::CardCast, 119.0f, 130.0f, 1.3f, 0, 11});
    snapshotLaunchCheckpoint();
}

BossDamageModifiers GameState::buildBossDamageModifiers(const PinballWorld& world) const {
    const ActiveRunSave& r = run();
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const SynergyCounts syn = synergies();
    const RunComputedStats st = computeStats(world);
    float stunBonus = 0.0f, stunCoins = 0.0f;
    for (int i = 0; i < r.relicCount; ++i) {
        const auto* d = data::findItemById(r.relicIds[i]);
        if (d && d->op == data::EffectOp::BarrierStunBonus) { stunBonus += d->valueA; stunCoins += d->valueB; }
    }
    BossDamageModifiers mods{};
    mods.baseBallDamage = 14.0f + static_cast<float>(r.baseDamageBonus) +
                          (slot_ ? static_cast<float>(slot_->metaLevels[3] * 2) : 0.0f);
    mods.tableMult = 1.0f;
    mods.comboMult = 1.0f + 0.14f * static_cast<float>(std::min<int>(10, std::max<int>(0, world.comboCount())));
    mods.starterBallMult = starter.bossDmgMult;
    mods.relicAndSynergyMult = std::min(4.8f, st.bossDmgMult * (1.0f + prepSurvivorDmgBonus_));
    if (ignitionTimer_ > 0.0f) {
        mods.tableMult *= (1.0f + ignitionBonusPct_ * 0.01f);
    }
    mods.oneHitBarriers = (syn.kinetic >= 4) || (starter.id == data::StarterBallId::Ironclad);
    mods.piercesMinions = starter.piercesMinions;
    for (int i = 0; i < r.relicCount; ++i) {
        const auto* d = data::findItemById(r.relicIds[i]);
        if (d && d->op == data::EffectOp::GlassFlippersCrit) mods.glassCritEnabled = true;
        if (d && d->op == data::EffectOp::LeadCoreHeavy) mods.leadCoreHeavy = true;
    }
    mods.barrierStunBonusSec = stunBonus; mods.barrierBonusCoins = 2 + static_cast<int>(stunCoins);
    mods.critChance01 = st.critChance01; mods.critMult = st.critMult;
    mods.phaseNextBarrier = (starter.gimmick == data::BallGimmick::AntimatterBarrierPhase) && antimatterPhaseReady_;
    mods.powerupTagMask = overclockActive_ ? 0x8u : 0x0u;
    return mods;
}

}
