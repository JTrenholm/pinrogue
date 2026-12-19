#pragma once

#include <cstdint>

#include "core/event_bus.h"
#include "core/pinball_world.h"
#include "core/rng.h"
#include "data/boss_data.h"
#include "data/constants.h"

namespace core {

struct BossDamageModifiers {
    float baseBallDamage = 14.0f;
    float tableMult = 1.0f;
    float comboMult = 1.0f;
    float starterBallMult = 1.0f;
    float relicAndSynergyMult = 1.0f;
    bool oneHitBarriers = false;
    bool piercesMinions = false;
    bool glassCritEnabled = false;
    bool leadCoreHeavy = false;
    float barrierStunBonusSec = 0.0f;
    int barrierBonusCoins = 10;
    float critChance01 = 0.0f;
    float critMult = 1.75f;
    bool phaseNextBarrier = false;
    uint8_t powerupTagMask = 0;
};

struct BossBarrier {
    bool active = false;
    float xPx = 0.0f;
    float yPx = 0.0f;
    float halfWPx = 24.0f;
    float halfHPx = 6.0f;
    int hp = 2;
    int maxHp = 2;
    float flashTimer = 0.0f;
    float hitCooldown = 0.0f;
    float ageSec = 0.0f;
};

struct BossMinion {
    bool active = false;
    float xPx = 0.0f;
    float yPx = 0.0f;
    float vxPx = 0.0f;
    float vyPx = 0.0f;
    float radiusPx = 9.0f;
    float spinRad = 0.0f;
    float hitCooldown = 0.0f;
};

struct HazardOrb {
    bool active = false;
    float xPx = 0.0f;
    float yPx = 0.0f;
    float vxPx = 0.0f;
    float vyPx = 0.0f;
    float radiusPx = 7.5f;
    float hitCooldown = 0.0f;
};

struct BossStepResult {
    int bossDamageDealt = 0;
    int coinsEarned = 0;
    int coinsDrained = 0;
    int xpEarned = 0;
    int barriersBroken = 0;
    int minionsKilled = 0;
    int cardShardsEarned = 0;
    int maxSingleHit = 0;
    int mortarHitsOnBoss = 0;
    float extraCharge01 = 0.0f;
    bool phasedBarrierNow = false;
    bool siphonTriggered = false;
    bool portalEntered = false;
    bool bossDefeatedNow = false;
    bool waveClearedNow = false;
};

/**
 * @brief Pure C++17 boss & encounter simulation (movement, telegraphed attacks, barriers, minions, hazard orbs, shield plates).
 */
class BossSystem {
public:
    static constexpr int kMaxHazardOrbs = 6;

    void reset();
    void startEncounter(data::BossId id, int floorNum, bool enragedBarrier,
                        bool oneHitBarriers, bool hardMode = false);
    void startEncounterSwarm();
    void spawnEncounterMinion(float xPx, float yPx, float vxPx, float vyPx);
    void spawnEncounterMortar(float xPx, float yPx, float vxPx, float vyPx);

    BossStepResult update(float dtSec, PinballWorld& world, const BossDamageModifiers& mods,
                          EventBus& bus, Rng& rng);

    int dealExternalDamage(int dmg, float srcX, float srcY, uint8_t tag, EventBus& bus);
    bool shockNearestMinion(int dmg, float srcX, float srcY, EventBus& bus, BossStepResult& out);
    int damageAllBarriers(int dmg, EventBus& bus, BossStepResult& out);
    int executeAllMinions(int dmgPerMinion, EventBus& bus, BossStepResult& out);
    void applySlow(float factor, float durationSec);
    void stunBoss(float durationSec);

    bool isActive() const { return active_; }
    bool hasActiveBossHull() const { return active_ && !encounterOnly_; }
    bool isDefeated() const { return defeated_; }
    bool isPortalOpen() const { return portalOpen_; }
    bool isEnraged() const { return enraged_; }
    bool isSpawning() const { return spawnGraceTimer_ > 0.0f || waveTransitionTimer_ > 0.0f; }
    float spawnGraceTimer() const { return spawnGraceTimer_; }

    const data::BossDef& def() const { return *def_; }
    int hp() const { return hp_; }
    int maxHp() const { return maxHp_; }
    int stage() const { return bossStage_; }
    int wave() const { return bossWave_; }
    int maxWaves() const { return bossMaxWaves_; }
    bool isMultiWave() const { return bossMaxWaves_ > 1; }
    bool isWaveTransition() const { return waveTransitionTimer_ > 0.0f; }
    const char* waveTitle() const;
    float hp01() const { return (maxHp_ > 0) ? (static_cast<float>(hp_) / static_cast<float>(maxHp_)) : 0.0f; }

    float xPx() const { return xPx_; }
    float yPx() const { return yPx_; }
    float radiusPx() const { return def_ ? def_->radiusPx : 19.0f; }
    bool hasMirrorTwin() const {
        return active_ && !defeated_ && !encounterOnly_ && def_ && def_->pattern == data::BossMovePattern::OrbitSplit;
    }
    float mirrorTwinXPx() const { return mirrorTwinXPx_; }
    float mirrorTwinYPx() const { return mirrorTwinYPx_; }
    uint8_t shieldPlatesMask() const { return shieldPlatesMask_; }
    float shieldPlateAngle() const { return shieldPlateAngle_; }
    float shieldCritWindowTimer() const { return shieldCritWindowTimer_; }
    bool isSiphoning() const { return siphonTimer_ > 0.0f && stunTimer_ <= 0.0f && !encounterOnly_; }
    float stunTimer() const { return stunTimer_; }
    float hitFlashTimer() const { return hitFlashTimer_; }

    bool isTelegraphing() const { return telegraphTimer_ > 0.0f; }
    float telegraphProgress01() const;
    data::BossAttackKind telegraphKind() const { return pendingAttack_; }

    bool isFlipperJammed() const { return flipperJamTimer_ > 0.0f; }
    float flipperSpeedScale() const { return (flipperJamTimer_ > 0.0f) ? 0.72f : 1.0f; }

    bool isIronGateActive() const { return ironGateTimer_ > 0.0f; }
    float ironGateXPx() const { return ironGateXPx_; }
    float ironGateYPx() const { return kIronGateYPx; }

    float portalXPx() const { return kPortalXPx; }
    float portalYPx() const { return kPortalYPx; }
    float portalAnimRad() const { return portalAnimRad_; }

    const BossBarrier& barrier(int i) const { return barriers_[i]; }
    const BossMinion& minion(int i) const { return minions_[i]; }
    const HazardOrb& hazardOrb(int i) const { return hazardOrbs_[i]; }

private:
    static constexpr float kPortalXPx = 119.0f;
    static constexpr float kPortalYPx = 130.0f;
    static constexpr float kIronGateYPx = 248.0f;
    static constexpr float kSpawnGraceSec = 1.50f;

    void openVictoryPortal();
    bool handleHpDepleted(EventBus& bus);
    void executeAttack(data::BossAttackKind kind, const BossDamageModifiers& mods, EventBus& bus, Rng& rng);
    void spawnBarrier(float xPx, float yPx, int hp);
    void spawnMinion(float xPx, float yPx, float vxPx, float vyPx);
    void spawnHazardOrb(float xPx, float yPx, float vxPx, float vyPx);
    void updateMovement(float dtSec, EventBus& bus);
    void resolveBarriers(PinballWorld& world, const BossDamageModifiers& mods, EventBus& bus, BossStepResult& out);
    void resolveShieldPlates(float dtSec, PinballWorld& world, EventBus& bus, BossStepResult& out);
    void resolveSiphon(float dtSec, PinballWorld& world, EventBus& bus, BossStepResult& out);
    void resolveHazardOrbs(float dtSec, PinballWorld& world, EventBus& bus, BossStepResult& out);
    void resolveIronGate(PinballWorld& world, EventBus& bus);
    void resolveMinions(float dtSec, PinballWorld& world, const BossDamageModifiers& mods, EventBus& bus, BossStepResult& out);
    void resolveBossHull(PinballWorld& world, const BossDamageModifiers& mods, EventBus& bus, Rng& rng, BossStepResult& out);
    bool checkSingleBossHull(float hx, float hy, int ballIdx, const BallSnapshot& ball,
                             PinballWorld& world, const BossDamageModifiers& mods,
                             EventBus& bus, Rng& rng, BossStepResult& out, bool isMirrorTwin);

    const data::BossDef* def_ = &data::kBossCatalog[0];
    bool active_ = false;
    bool encounterOnly_ = false;
    bool defeated_ = false;
    bool portalOpen_ = false;
    bool enraged_ = false;
    bool useSecondaryNext_ = false;
    bool hardMode_ = false;
    bool pendingWave3Meltdown_ = false;

    int hp_ = 0;
    int maxHp_ = 1;
    int bossStage_ = 1;
    int bossWave_ = 1;
    int bossMaxWaves_ = 1;
    float waveTransitionTimer_ = 0.0f;
    float warpBlinkTimer_ = 0.0f;
    bool warpOnRight_ = false;
    float xPx_ = 119.0f;
    float yPx_ = 130.0f;
    float mirrorTwinXPx_ = 119.0f;
    float mirrorTwinYPx_ = 124.0f;
    float moveTime_ = 0.0f;
    float spawnGraceTimer_ = 0.0f;
    float stunTimer_ = 0.0f;
    float hitFlashTimer_ = 0.0f;
    float attackCooldown_ = 4.0f;
    float telegraphTimer_ = 0.0f;
    data::BossAttackKind pendingAttack_ = data::BossAttackKind::ChargedBarrier;

    uint8_t shieldPlatesMask_ = 0;
    float shieldPlateAngle_ = 0.0f;
    float shieldCritWindowTimer_ = 0.0f;
    float siphonTimer_ = 0.0f;
    float siphonTickAccum_ = 0.0f;
    float slowFactor_ = 1.0f;
    float slowTimer_ = 0.0f;

    float flipperJamTimer_ = 0.0f;
    float ironGateTimer_ = 0.0f;
    float ironGateXPx_ = 119.0f;
    float ironGatePhase_ = 0.0f;
    float ironGateCooldown_ = 0.0f;

    float portalAutoTimer_ = 0.0f;
    float portalAnimRad_ = 0.0f;

    BossBarrier barriers_[cfg::kMaxBarriers]{};
    BossMinion minions_[cfg::kMaxMinions]{};
    HazardOrb hazardOrbs_[kMaxHazardOrbs]{};
    float ballHitCooldowns_[cfg::kMaxBalls]{};
};

} // namespace core
