#pragma once

#include <cstddef>
#include <cstdint>

#include "core/boss_system.h"
#include "core/challenge_system.h"
#include "core/event_bus.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "core/save_system.h"
#include "data/items_data.h"
#include "data/tables_data.h"

namespace core {

struct RunComputedStats {
    float bossDmgMult = 1.0f;
    float critChance01 = 0.0f;
    float critMult = 1.65f;
    float chargeRateMult = 1.0f;
    float comboWindowMult = 1.0f;
    float xpMult = 1.0f;
    float coinMult = 1.0f;
    float dreadRateMult = 1.0f;
    float ballSpeedScale = 1.0f;
    float gravityScale = 1.0f;
    float flipperPowerScale = 1.0f;
    float shopDiscount01 = 0.0f;
    float synergyBoostMult = 1.0f;
    int extraPrepBalls = 0;
    int maxHullHearts = 3;
    int cursedCount = 0;
    int mountedSocketCount = 0;
    float cardPowerMult = 1.0f;
    float cardEchoChance01 = 0.0f;
    int bonusKickbackLevels = 0;
};

struct ItemActionContext {
    ActiveRunSave& run;
    SaveSlot* slot = nullptr;
    PinballWorld& world;
    BossSystem& boss;
    BossStepResult& bossAccum;
    EventBus& bus;
    Rng& rng;
    const RunComputedStats& stats;
    float* handCharge01 = nullptr;
    float* socketCooldowns = nullptr;
    float* socketFlash = nullptr;
    uint8_t* socketCounters = nullptr;
    float& voltTimer;
    float& magnetTimer;
    float& bulletTimeTimer;
    float& floatTimer;
    float& cardPowerBonus01;
    bool& overclockActive;
    uint16_t& lastCastCardId;
    bool& warpAnchorUsedFloor;
    int& goldMintCounter;
    int& hiveQueenCounter;
    float& ignitionTimer;
    float& ignitionBonusPct;
    float& gravityRailsCd;
    float& overdriveBoardTimer;
    int& vampireFlipperHits;
    bool& vampireHealUsedFloor;
    bool fromBallFlipperHit = false;
    int swarmCount = 0;
    int voltCount = 0;
    bool isEncounterOrBoss = false;
    char* statusBuf = nullptr;
    size_t statusSize = 0;

    void setStatusFmt(const char* fmt, ...) const;
    void addXpScaled(int rawXp) const;
    void addCoinsScaled(int rawCoins) const;
    void addCharge(float delta, int skipIdx = -1) const;
    int dealBossOrMinionDmg(int dmg, float x, float y, uint8_t tag) const;
};

bool isItemEligibleForRun(const SaveSlot* slot, const data::ItemDef& item, bool isHardOrInfinite);
uint16_t biomeMegaSignatureItem(data::BiomeId biome);
void unlockBiomeMegaRewards(SaveSlot& slot, data::BiomeId biome, ChallengeToastQueue& toasts);
void unlockBaseHardItems(SaveSlot& slot);
int countCursedItems(const ActiveRunSave& run);

RunComputedStats computeRunStats(const ActiveRunSave& run, const SaveSlot* slot,
                                 const PinballWorld& world,
                                 int kin, int swm, int vlt, int grd,
                                 float bulletTimeTimer,
                                 float gamblerDmgMult, float gamblerCoinMult);

void fireRelicTriggers(data::TriggerKind trig, float srcX, float srcY, ItemActionContext& ctx);
void fireKickbackRelics(float srcX, float srcY, ItemActionContext& ctx);
void applyBallGimmickStep(float dtSec, ItemActionContext& ctx);
void executeActiveCard(int handIdx, const data::ItemDef& def, bool isMk2, ItemActionContext& ctx);
void triggerSocketPiece(int socketIdx, data::TablePieceKind pk, int ballIdx,
                        bool allowEcho, ItemActionContext& ctx);
void stepAutoSockets(float dtSec, ItemActionContext& ctx);

}
