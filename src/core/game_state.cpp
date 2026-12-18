#include "core/game_state.h"

#include <algorithm>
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

} // namespace

void GameState::bindSlot(SaveSlot* slot, int slotIndex) {
    slot_ = slot;
    slotIndex_ = slotIndex;
}

void GameState::setStatus(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(statusLine_, sizeof(statusLine_), fmt, args);
    va_end(args);
}

RunPhase GameState::phase() const {
    return static_cast<RunPhase>(run().phase);
}

bool GameState::isPlayablePhase() const {
    const RunPhase p = phase();
    return p == RunPhase::PrepBalls || p == RunPhase::BossBattle;
}

const ActiveRunSave& GameState::run() const {
    if (!slot_) return fallbackRun_;
    if (static_cast<RunPhase>(slot_->run.phase) == RunPhase::RunSummary ||
        (!slot_->run.active && summaryCache_.floorNum > 0 &&
         static_cast<RunPhase>(summaryCache_.phase) == RunPhase::RunSummary)) {
        return summaryCache_;
    }
    return slot_->run;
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

void GameState::persistCheckpoint() { if (slot_) saveSaveSlot(slotIndex_, *slot_); }

void GameState::snapshotLaunchCheckpoint() {
    launchCheckpoint_ = slot_ ? slot_->run : fallbackRun_;
    hasLaunchCheckpoint_ = (launchCheckpoint_.active != 0);
    persistCheckpoint();
}

bool GameState::saveLaunchCheckpointToSlot() {
    if (!slot_) return false;
    if (hasLaunchCheckpoint_ && launchCheckpoint_.active) slot_->run = launchCheckpoint_;
    return saveSaveSlot(slotIndex_, *slot_);
}

void GameState::abandonRun() {
    pendingSocket_ = {}; hasLaunchCheckpoint_ = false; launchCheckpoint_ = {}; summaryCache_ = {};
    if (slot_) { clearActiveRun(*slot_); saveSaveSlot(slotIndex_, *slot_); }
    else fallbackRun_ = {};
}

void GameState::beginNewRun(Rng& rng, data::StarterBallId ballId, uint8_t modeFlags) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r = ActiveRunSave{};
    r.active = 1; r.phase = static_cast<uint8_t>(RunPhase::StarterPick);
    r.modeFlags = modeFlags;
    r.starterBallId = static_cast<uint8_t>(ballId); r.runSeed = rng.nextU32(); r.floorNum = 1;

    data::BiomeId pool[data::kBiomeCount]{};
    int poolCount = 0;
    for (int i = 0; i < data::kBiomeCount; ++i) {
        const auto b = static_cast<data::BiomeId>(i);
        if (data::isStandardActBiome(b)) pool[poolCount++] = b;
    }
    const data::BiomeId startBiome = (poolCount > 0)
        ? pool[rng.rangeInt(0, poolCount - 1)]
        : data::BiomeId::ArcadeCrypt;
    r.currentBiomeId = static_cast<uint8_t>(startBiome);
    r.visitedBiomesMask = static_cast<uint16_t>(1u << r.currentBiomeId);
    r.nextBiomeA = r.nextBiomeB = r.currentBiomeId;
    r.activeFloorVariant = 0;
    r.prepBallsLeft = 3; r.bossHullHearts = 3;
    r.handCardCount = 0;

    summaryCache_ = {}; pendingSocket_ = {};
    for (int i = 0; i < data::kMaxHandCards; ++i) handCharge01_[i] = 0.0f;
    for (int i = 0; i < cfg::kMaxSockets; ++i) { socketCooldowns_[i] = 0.0f; socketFlash_[i] = 0.0f; }
    voltTimer_ = magnetTimer_ = debtTaxTimer_ = gildedHoldTimer_ = skillChainTimer_ = bossFightSec_ = 0.0f;
    overclockActive_ = twinCompanionSpawned_ = false;
    skillChainStage_ = cardShards_ = voltHitCounter_ = voltCoreHitCounter_ = 0;
    rollOffers(false, true, rng);
    setStatus("PICK A STARTER ITEM");
    snapshotLaunchCheckpoint();
}

void GameState::resumeFromSave(PinballWorld& world, BossSystem& boss, Rng& rng) {
    if (!slot_ || !slot_->run.active) {
        beginNewRun(rng);
        return;
    }
    launchCheckpoint_ = slot_->run;
    hasLaunchCheckpoint_ = (slot_->run.active != 0);
    const RunPhase p = static_cast<RunPhase>(slot_->run.phase);
    pendingSocket_ = {};
    for (int i = 0; i < data::kMaxHandCards; ++i) handCharge01_[i] = 0.0f;
    for (int i = 0; i < cfg::kMaxSockets; ++i) { socketCooldowns_[i] = 0.0f; socketFlash_[i] = 0.0f; }
    voltTimer_ = magnetTimer_ = debtTaxTimer_ = gildedHoldTimer_ = skillChainTimer_ = 0.0f;
    overclockActive_ = twinCompanionSpawned_ = false;
    skillChainStage_ = cardShards_ = 0;

    if (p == RunPhase::StarterPick) { rollOffers(false, true, rng); setStatus("PICK A STARTER ITEM"); }
    else if (p == RunPhase::LevelUpDraft) { rollOffers(false, false, rng); setStatus("LEVEL UP DRAFT!"); }
    else if (p == RunPhase::BetweenShop) { rollOffers(true, false, rng); setStatus("CRYPT SHOP"); }
    else if (p == RunPhase::BoardRoulette) {
        if (slot_->run.nextOptionA == slot_->run.nextOptionB) rollRouletteOptions(rng);
        setStatus("CHOOSE NEXT BOARD");
    } else if (p == RunPhase::BossBattle) {
        prepareFloorLaunch(world, static_cast<data::BiomeId>(slot_->run.currentBiomeId),
                           static_cast<data::FloorMutatorId>(slot_->run.currentMutatorId),
                           slot_->run.floorNum, slot_->run.activeFloorVariant);
        const SynergyCounts syn = synergies();
        const bool oneHit = (syn.kinetic >= 4) || (slot_->run.starterBallId == static_cast<uint8_t>(data::StarterBallId::Ironclad));
        bossFightSec_ = 0.0f;
        boss.startEncounter(static_cast<data::BossId>(slot_->run.activeBossId),
                            slot_->run.floorNum, slot_->run.dread01 >= 1.0f, oneHit, isHardMode());
        setStatus("BOSS: %s", boss.def().name);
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
    const cfg::TuningConfig saved = world.tuning();
    const int floorInAct = ((std::max(1, floorNum) - 1) % 4) + 1;
    world.init(data::buildFloorTable(biomeId, floorInAct, variantSeed, nullptr), saved);
    (void)mutatorId;
    world.spawnBallInShooter(primaryBallType());
    world.setKickbackArmed(true);
    twinCompanionSpawned_ = false;
}

bool GameState::hasRelicOp(data::EffectOp op, float* outSumA, float* outSumB) const {
    const ActiveRunSave& r = run();
    bool found = false;
    float sumA = 0.0f, sumB = 0.0f;
    for (int i = 0; i < r.relicCount; ++i) {
        const data::ItemDef* def = data::findItemById(r.relicIds[i]);
        if (def && def->op == op) {
            found = true;
            sumA += def->valueA;
            sumB += def->valueB;
        }
    }
    if (outSumA) *outSumA = sumA;
    if (outSumB) *outSumB = sumB;
    return found;
}

int GameState::countSocketPiece(data::TablePieceKind kind) const {
    const ActiveRunSave& r = run();
    int c = 0;
    for (int i = 0; i < cfg::kMaxSockets; ++i) {
        if (static_cast<data::TablePieceKind>(r.socketPieces[i]) == kind) ++c;
    }
    return c;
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
        if (pk == data::TablePieceKind::TeslaCoil || pk == data::TablePieceKind::GravWell) ++sc.volt;
        else if (pk == data::TablePieceKind::RailBooster || pk == data::TablePieceKind::Sawblade) ++sc.kinetic;
        else if (pk == data::TablePieceKind::ChainSpinner) ++sc.swarm;
        else if (pk == data::TablePieceKind::CoinMint) ++sc.greed;
    }
    return sc;
}

void GameState::enterBossBattle(PinballWorld& world, BossSystem& boss, bool enragedBarrier, EventBus& bus) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    pendingSocket_ = {};
    world.clearBalls();
    world.spawnBallInShooter(primaryBallType());
    twinCompanionSpawned_ = false;
    world.setKickbackArmed(!enragedBarrier);

    const data::BossId bid = data::bossIdForFloorAndBiome(
        r.floorNum, static_cast<data::BiomeId>(r.currentBiomeId));
    r.activeBossId = static_cast<uint8_t>(bid);
    r.bossHullHearts = 3;
    r.runBossFlawless = 1;
    bossFightSec_ = 0.0f;
    r.phase = static_cast<uint8_t>(RunPhase::BossBattle);
    const SynergyCounts syn = synergies();
    const bool oneHit = (syn.kinetic >= 4) ||
        (r.starterBallId == static_cast<uint8_t>(data::StarterBallId::Ironclad));
    boss.startEncounter(bid, r.floorNum, enragedBarrier, oneHit, isHardMode());
    setStatus(enragedBarrier ? "DREAD MAX! ENRAGED %s!" : "BOSS: %s!", boss.def().name);
    bus.push({EventType::CardCast, 119.0f, 130.0f, 1.3f, 0, 2});
    snapshotLaunchCheckpoint();
}

void GameState::debugJumpToBoss(PinballWorld& world, BossSystem& boss, EventBus& bus) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    if ((r.floorNum % 4) != 0) r.floorNum = ((r.floorNum - 1) / 4 + 1) * 4;
    enterBossBattle(world, boss, false, bus);
}

void GameState::debugJumpToFinalBoss(bool hardMode, PinballWorld& world, BossSystem& boss,
                                     const cfg::TuningConfig& baseTuning, EventBus& bus) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    pendingSocket_ = {};
    r.active = 1;
    r.floorNum = 20;
    r.currentBiomeId = static_cast<uint8_t>(data::BiomeId::CosmicCore);
    r.activeFloorVariant = 0;
    if (hardMode) r.modeFlags |= 0x1u; else r.modeFlags &= ~0x1u;
    r.prepBallsLeft = 0; r.bossHullHearts = 3; r.dread01 = 0.0f;
    world.init(data::getTableForBiome(data::BiomeId::CosmicCore), baseTuning);
    world.applyTuning(effectiveTuning(baseTuning, world));
    enterBossBattle(world, boss, false, bus);
}

void GameState::debugJumpToBiome(data::BiomeId biome, PinballWorld& world, BossSystem& boss,
                                 const cfg::TuningConfig& baseTuning, EventBus& bus) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    pendingSocket_ = {};
    r.active = 1;
    r.currentBiomeId = static_cast<uint8_t>(biome);
    r.activeFloorVariant = 0;
    r.visitedBiomesMask |= static_cast<uint16_t>(1u << static_cast<int>(biome));
    if (biome == data::BiomeId::CosmicCore) r.floorNum = 17;
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    r.prepBallsLeft = 3; r.bossHullHearts = 3; r.dread01 = 0.0f;
    boss.reset();
    world.init(data::getTableForBiome(biome), baseTuning);
    world.applyTuning(effectiveTuning(baseTuning, world));
    world.spawnBallInShooter(primaryBallType());
    world.setKickbackArmed(true);
    twinCompanionSpawned_ = false;
    setStatus("WARP: %s", data::biomeShortName(biome));
    bus.push({EventType::PortalEntered, 119.0f, 160.0f, 1.2f, static_cast<int>(biome), 3});
    snapshotLaunchCheckpoint();
}

BossDamageModifiers GameState::buildBossDamageModifiers(const PinballWorld& world) const {
    const ActiveRunSave& r = run();
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(r.starterBallId));
    const SynergyCounts syn = synergies();

    float relicMult = 1.0f;
    if (hasRelicOp(data::EffectOp::LeadCoreHeavy)) relicMult *= 2.80f;
    if (hasRelicOp(data::EffectOp::LastStandDmg) && r.prepBallsLeft <= 1) relicMult *= 1.80f;
    if (hasRelicOp(data::EffectOp::DebtCollectorTax)) relicMult *= (1.0f + static_cast<float>(r.coins / 50));
    if (syn.kinetic >= 2) relicMult *= 1.25f;
    if (syn.greed >= 2) relicMult *= (1.0f + 0.01f * static_cast<float>(r.coins / 5));

    float stunBonus = 0.0f, stunCoins = 0.0f;
    hasRelicOp(data::EffectOp::BarrierStunBonus, &stunBonus, &stunCoins);

    BossDamageModifiers mods{};
    mods.baseBallDamage = 14.0f + static_cast<float>(r.baseDamageBonus) +
                          (slot_ ? static_cast<float>(slot_->metaLevels[3] * 2) : 0.0f);
    mods.tableMult = 1.0f + 0.05f * static_cast<float>(std::max<int>(0, static_cast<int>(r.floorNum) - 1));
    mods.comboMult = 1.0f + 0.18f * static_cast<float>(std::min<int>(10, std::max<int>(0, world.comboCount())));
    mods.starterBallMult = starter.bossDmgMult;
    mods.relicAndSynergyMult = relicMult;
    mods.oneHitBarriers = (syn.kinetic >= 4) || (starter.id == data::StarterBallId::Ironclad);
    mods.piercesMinions = starter.piercesMinions;
    mods.glassCritEnabled = hasRelicOp(data::EffectOp::GlassFlippersCrit);
    mods.leadCoreHeavy = hasRelicOp(data::EffectOp::LeadCoreHeavy);
    mods.barrierStunBonusSec = stunBonus; mods.barrierBonusCoins = 10 + static_cast<int>(stunCoins);
    mods.powerupTagMask = overclockActive_ ? 0x8u : 0x0u;
    return mods;
}

} // namespace core
