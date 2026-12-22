#pragma once

#include <box2d/box2d.h>
#include <cstdint>
#include <memory>
#include <vector>

#include "core/event_bus.h"
#include "core/light_show.h"
#include "core/rng.h"
#include "data/constants.h"
#include "data/tables_data.h"
#include "data/tuning.h"

namespace core {

enum class BallType : uint8_t { Silver = 0, Volt, Iron, Mini };

struct PinballInput {
    bool leftFlipper = false;
    bool rightFlipper = false;
    bool plungerHeld = false;
    float nudgeX = 0.0f;
    float nudgeY = 0.0f;
};

struct BallSnapshot {
    static constexpr int kTrailLen = 10;

    bool active = false;
    BallType type = BallType::Silver;
    float xPx = 0.0f;
    float yPx = 0.0f;
    float vxPx = 0.0f;
    float vyPx = 0.0f;
    float radiusPx = 7.0f;
    bool captured = false;
    bool inPlayfield = false;
    bool onRail = false;
    int8_t activeRampIdx = -1;
    float railProgress = 0.0f;
    bool rescuing = false;
    float rescueProgress01 = 0.0f;
    int16_t visualContentSpriteIdx = -1;
    uint8_t visualStarterBallId = 0xFFu;
    data::Vec2 trail[kTrailLen]{};
    int trailHead = 0;
    int trailCount = 0;

    data::Vec2 trailPointNewestFirst(int i) const {
        if (i < 0 || i >= trailCount) return {xPx, yPx};
        int idx = (trailHead - 1 - i + kTrailLen * 2) % kTrailLen;
        return trail[idx];
    }
};

struct FlipperSnapshot {
    float pivotXPx = 0.0f;
    float pivotYPx = 0.0f;
    float angleRad = 0.0f;
    float lengthPx = 40.0f;
    bool isRight = false;
    bool pressed = false;
};

struct BumperSnapshot {
    float xPx = 0.0f;
    float yPx = 0.0f;
    float radiusPx = 13.0f;
    bool isAmber = false;
    float flashTimer = 0.0f;
    float recoil01 = 0.0f;
};

struct SlingshotSnapshot {
    data::Vec2 vertsPx[3]{};
    bool isRight = false;
    float flashTimer = 0.0f;
};

struct GearSnapshot {
    float xPx = 0.0f;
    float yPx = 0.0f;
    float radiusPx = 13.0f;
    float angleRad = 0.0f;
    float flashTimer = 0.0f;
};

struct MovingObstacleSnapshot {
    float xPx = 0.0f;
    float yPx = 0.0f;
    float radiusPx = 11.0f;
    bool isAmber = true;
    float flashTimer = 0.0f;
    float recoil01 = 0.0f;
};

enum class WireKind : uint8_t {
    Wall = 0, OneWayGate, Bumper, Slingshot, Flipper, Ball, Hole, Spinner,
    Rollover, DropTarget, AlcoveGate, Post, RampEntry, GearHazard, WarpPortal,
    MovingObstacle, RetractWall
};

struct WireSegment { float x1 = 0.0f, y1 = 0.0f, x2 = 0.0f, y2 = 0.0f; uint8_t kind = 0; };
struct WireCircle  { float x = 0.0f, y = 0.0f, radius = 0.0f; uint8_t kind = 0; };
struct WirePoly    { data::Vec2 verts[8]{}; int count = 0; uint8_t kind = 0; };

class PinballWorld {
public:
    PinballWorld() = default;
    ~PinballWorld();

    PinballWorld(const PinballWorld&) = delete;
    PinballWorld& operator=(const PinballWorld&) = delete;

    bool init(const data::TableDef& table, const cfg::TuningConfig& tuning);
    void shutdown();
    void reset();
    void applyTuning(const cfg::TuningConfig& tuning);

    int spawnBall(float xPx, float yPx, BallType type = BallType::Silver,
                  float vxMps = 0.0f, float vyMps = 0.0f, bool canBallSave = true);
    int spawnPlayfieldBall(float xPx, float yPx, float vxMps, float vyMps,
                           BallType type = BallType::Silver, bool canBallSave = true);
    int spawnBallInShooter(BallType type = BallType::Silver);
    void clearBalls();
    void sacrificeActiveBalls(EventBus& bus);
    void applyBallImpulse(int ballIdx, float ixNs, float iyNs);
    void clampBallVelocity(int ballIdx, float maxSpeedMps);
    void boostBallVelocity(int ballIdx, float dirX, float dirY, float impulseNs, float maxSpeedFrac = 0.95f);
    void launchBallVelocity(int ballIdx, float vxMps, float vyMps);
    void warpBallTo(int ballIdx, float xPx, float yPx, float vxMps, float vyMps);
    void addBallSaveTime(float sec);
    void setKickbackArmed(bool armed);
    void setMaxKickbackCharges(int maxCharges);
    void addKickbackCharge(int delta = 1);
    void refillKickbackCharges();
    void triggerCenterPost(float durationSec, EventBus& bus);
    void setFlipperSpeedScale(float scale);
    void setComboDecayScale(float scale);
    void setBallDensityScale(float scale);
    void setBallVisual(int ballIdx, uint8_t starterBallId, int16_t contentSpriteIdx);
    void setMultiballExtraCount(int extraCount);
    void addCombo(int delta, float decaySec);
    void setBossArenaActive(bool active, EventBus* bus = nullptr);

    void step(float dtSec, const PinballInput& input, EventBus& bus, Rng& rng);

    const data::TableDef& table() const { return *table_; }
    const cfg::TuningConfig& tuning() const { return tuning_; }

    int activeBallCount() const;
    bool hasBallInShooter() const;
    int inPlayfieldBallCount() const;
    bool isBallSaveRescuing() const;
    int rampClearedCount() const { return rampClearedCount_; }
    constexpr int maxBalls() const { return cfg::kMaxBalls; }
    const BallSnapshot& ball(int i) const { return ballSnaps_[i]; }

    int flipperCount() const { return flipperCount_; }
    const FlipperSnapshot& leftFlipper() const { return flipperSnaps_[0]; }
    const FlipperSnapshot& rightFlipper() const { return flipperSnaps_[1]; }
    const FlipperSnapshot& flipper(int i) const { return flipperSnaps_[i]; }

    int bumperCount() const { return table_ ? table_->bumperCount : 0; }
    const BumperSnapshot& bumper(int i) const { return bumperSnaps_[i]; }

    int slingshotCount() const { return table_ ? table_->slingshotCount : 0; }
    const SlingshotSnapshot& slingshot(int i) const { return slingshotSnaps_[i]; }

    int gearCount() const { return table_ ? table_->gearCount : 0; }
    const GearSnapshot& gear(int i) const { return gearSnaps_[i]; }
    int movingObstacleCount() const { return table_ ? table_->movingObstacleCount : 0; }
    const MovingObstacleSnapshot& movingObstacle(int i) const { return movingObstacleSnaps_[i]; }
    float warpFlashTimer(int i) const { return (i >= 0 && i < 2) ? warpFlashTimer_[i] : 0.0f; }

    bool rolloverLit(int i) const;
    int rolloverLitCount() const;
    bool dropTargetDown(int i) const;
    int dropTargetsDownCount() const;
    bool alcoveUnlocked(int i) const;

    float plungerCharge01() const { return plungerCharge01_; }
    float spinnerAngleRad() const { return spinnerAngleRad_; }
    float ballSaveTimer() const { return ballSaveTimer_; }
    bool isCenterPostRaised() const { return centerPostTimer_ > 0.0f; }
    float centerPostTimer() const { return centerPostTimer_; }
    bool isKickbackArmed() const { return kickbackCharges_ > 0; }
    int kickbackCharges() const { return kickbackCharges_; }
    int maxKickbackCharges() const { return maxKickbackCharges_; }
    float kickbackFlashTimer() const { return kickbackFlashTimer_; }
    int lockedBalls() const { return lockedBalls_; }
    bool isTilted() const { return tilted_; }
    float nudgeHeat() const { return nudgeHeat_; }
    int comboCount() const { return comboCount_; }
    bool isBossArenaActive() const { return bossArenaActive_; }
    float arenaRetract01() const { return arenaRetract01_; }
    bool isBumperRetracting(int i) const;
    bool isGearRetracting(int i) const;
    bool isMovingObstacleRetracting(int i) const;

    int ledCount() const { return table_ ? table_->ledCount : 0; }
    LedState ledState(int i) const { return ledStates_[i]; }
    data::Vec2 ledPos(int i) const { return table_->leds[i]; }
    const LightShow& lightShow() const { return lightShow_; }

    const std::vector<WireSegment>& wallSegments() const { return wallSegments_; }
    const std::vector<WireCircle>& circleFixtures() const { return circleFixtures_; }
    const std::vector<WirePoly>& polygonFixtures() const { return polygonFixtures_; }

private:
    enum class HitKind : uint8_t {
        Bumper = 0, Slingshot, Spinner, Hole, Rollover, DropTarget, RampEntry, Kickback, GearHazard,
        MovingObstacle, Flipper
    };

    struct PendingHit { HitKind kind = HitKind::Bumper; int ballIndex = -1; int targetIndex = -1; };

    struct BallSlot {
        b2Body* body = nullptr;
        b2Fixture* fixture = nullptr;
        bool active = false;
        BallType type = BallType::Silver;
        float radiusPx = 7.0f;
        bool inPlayfield = false;
        bool captured = false;
        int capturedHoleIdx = -1;
        float captureTimer = 0.0f;
        float holeCooldown = 0.0f;
        bool onRail = false;
        int activeRampIdx = -1;
        float railProgress = 0.0f;
        float railSpeedU = 0.78f;
        float railCooldown = 0.0f;
        int railTickStep = 0;
        float warpCooldown = 0.0f;
        bool rescuing = false;
        float rescueTimer = 0.0f;
        data::Vec2 rescueStartPx{};
        float stuckSec = 0.0f;
        data::Vec2 trapAnchorPx{};
        float trapSec = 0.0f;
        uint8_t rapidBumperHits = 0;
        float rapidBumperTimer = 0.0f;
        bool canBallSave = true;
        int16_t visualContentSpriteIdx = -1;
        uint8_t visualStarterBallId = 0xFFu;
    };

    struct FlipperSlot {
        b2Body* body = nullptr;
        b2Fixture* fixture = nullptr;
        b2RevoluteJoint* joint = nullptr;
        bool prevPressed = false;
    };

    class ContactListener final : public b2ContactListener {
    public:
        explicit ContactListener(PinballWorld* owner) : owner_(owner) {}
        void BeginContact(b2Contact* contact) override;
        void PreSolve(b2Contact* contact, const b2Manifold* oldManifold) override;
    private:
        PinballWorld* owner_ = nullptr;
    };

    static constexpr int kMaxPendingHits = 32;
    static constexpr int kMaxRetractWallFixtures = 32;
    static constexpr float kRescueDurationSec = 0.75f;
    static constexpr float kFlipperTorqueScale = 10.0f;
    static constexpr float kArenaRetractDurationSec = 0.85f;
    static constexpr float kArenaRetractMaskThreshold = 0.45f;

    enum class FixtureKind : uint8_t {
        Wall = 0, OneWayGate, Bumper, Slingshot, Spinner, Hole,
        Flipper, Ball, Rollover, DropTarget, AlcoveGate, Post, RampEntry,
        CenterPost, Kickback, GearHazard, MovingObstacle
    };

    static constexpr uintptr_t packFixtureData(FixtureKind kind, int index) {
        return (static_cast<uintptr_t>(kind) << 8) | static_cast<uintptr_t>(index & 0xFF);
    }
    static constexpr FixtureKind unpackFixtureKind(uintptr_t ptr) {
        return static_cast<FixtureKind>((ptr >> 8) & 0xFF);
    }
    static constexpr int unpackFixtureIndex(uintptr_t ptr) {
        return static_cast<int>(ptr & 0xFF);
    }

    void buildTableGeometry();
    data::FlipperDef flipperDefAt(int i) const;
    bool shouldRetractBumper(int i) const;
    bool shouldRetractGear(int i) const;
    bool shouldRetractMovingObstacle(int i) const;
    void syncArenaFixtures(bool retracted);
    void updateMovingObstacles(float dtSec);
    void updateAlcoveGate(int idx);
    void setDropTargetActive(int idx, bool active);
    void setCenterPostRaised(bool raised);
    void raiseCenterPost(float durationSec, EventBus& bus);
    void unlockAlcove(int idx, EventBus& bus);
    void updateFlippers(const PinballInput& input, EventBus& bus);
    void updatePlunger(const PinballInput& input);
    void updateNudge(float dtSec, const PinballInput& input, EventBus& bus);
    void processPendingHits(EventBus& bus, Rng& rng);
    void fireKickback(BallSlot& bs, EventBus& bus);
    void updateHolesAndDrains(float dtSec, EventBus& bus, Rng& rng);
    void syncSnapshotsAndWireframes();
    void pushTrailSample(BallSnapshot& snap, float xPx, float yPx);
    float massScaleForBall(const BallSlot& bs, float minScale = 0.55f, float maxScale = 3.2f) const;
    void destroyBallSlot(int idx);

    const data::TableDef* table_ = nullptr;
    data::TableDef ownedTable_{};
    cfg::TuningConfig tuning_{};
    ContactListener contactListener_{this};
    std::unique_ptr<b2World> world_;
    b2Body* groundBody_ = nullptr;
    BallSlot balls_[cfg::kMaxBalls]{};
    BallSnapshot ballSnaps_[cfg::kMaxBalls]{};
    FlipperSlot flippers_[data::kMaxFlippers]{};
    FlipperSnapshot flipperSnaps_[data::kMaxFlippers]{};
    int flipperCount_ = 2;
    BumperSnapshot bumperSnaps_[data::kMaxBumpers]{};
    b2Fixture* bumperFixtures_[data::kMaxBumpers]{};
    float bumperCooldowns_[data::kMaxBumpers]{};
    SlingshotSnapshot slingshotSnaps_[data::kMaxSlingshots]{};
    float slingCooldowns_[data::kMaxSlingshots]{};
    GearSnapshot gearSnaps_[data::kMaxGears]{};
    b2Fixture* gearFixtures_[data::kMaxGears]{};
    float gearCooldowns_[data::kMaxGears]{};
    b2Body* movingObstacleBodies_[data::kMaxMovingObstacles]{};
    b2Fixture* movingObstacleFixtures_[data::kMaxMovingObstacles]{};
    MovingObstacleSnapshot movingObstacleSnaps_[data::kMaxMovingObstacles]{};
    float movingObstacleCooldowns_[data::kMaxMovingObstacles]{};
    b2Fixture* retractWallFixtures_[kMaxRetractWallFixtures]{};
    int retractWallFixtureCount_ = 0;
    bool bossArenaActive_ = false;
    float arenaRetract01_ = 0.0f;
    bool arenaFixturesRetracted_ = false;
    float simTimeSec_ = 0.0f;
    float warpFlashTimer_[2]{};
    bool rolloverLit_[data::kMaxRollovers]{};
    float rolloverCooldowns_[data::kMaxRollovers]{};
    bool dropTargetDown_[data::kMaxDropTargets]{};
    b2Fixture* dropTargetFixtures_[data::kMaxDropTargets]{};
    float dropResetTimer_ = 0.0f;
    bool alcoveUnlocked_[data::kMaxHoles]{};
    b2Fixture* alcoveGateFixtures_[data::kMaxHoles]{};
    b2Fixture* centerPostFixture_ = nullptr;
    b2Fixture* kickbackFixture_ = nullptr;
    PendingHit pendingHits_[kMaxPendingHits]{};
    int pendingHitCount_ = 0;

    float plungerCharge01_ = 0.0f;
    bool prevPlungerHeld_ = false;
    float spinnerAngleRad_ = 0.0f;
    float spinnerVelRadPerSec_ = 0.0f;
    float spinnerTickAccum_ = 0.0f;
    float spinnerCooldown_ = 0.0f;
    float ballSaveTimer_ = 0.0f;
    bool ballSaveArmed_ = false;
    float nudgeHeat_ = 0.0f;
    float nudgeCooldown_ = 0.0f;
    bool tilted_ = false;
    int comboCount_ = 0;
    float comboDecayTimer_ = 0.0f;
    float flipperSpeedScale_ = 1.0f;
    float comboDecayScale_ = 1.0f;
    float ballDensityScale_ = 1.0f;
    int rampClearedCount_ = 0;
    int rampKickbackCounter_ = 0;
    float centerPostTimer_ = 0.0f;
    int kickbackCharges_ = 1;
    int maxKickbackCharges_ = 1;
    int multiballExtraCount_ = 2;
    float kickbackCooldown_ = 0.0f;
    float kickbackFlashTimer_ = 0.0f;
    float flipperHitCooldown_[cfg::kMaxBalls]{};
    int lockedBalls_ = 0;
    LightShow lightShow_{};
    LedState ledStates_[data::kMaxLeds]{};
    std::vector<WireSegment> wallSegments_;
    std::vector<WireCircle> circleFixtures_;
    std::vector<WirePoly> polygonFixtures_;
    size_t staticCircleCount_ = 0;
    size_t staticPolyCount_ = 0;
};

}
