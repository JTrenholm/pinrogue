#pragma once

#include <cmath>
#include <cstdint>

namespace data {

constexpr int kMaxWallPolylines = 16;
constexpr int kMaxPolylinePts = 12;
constexpr int kMaxBumpers = 5;
constexpr int kMaxSlingshots = 2;
constexpr int kMaxHoles = 6;
constexpr int kMaxRollovers = 3;
constexpr int kMaxDropTargets = 3;
constexpr int kMaxPosts = 10;
constexpr int kMaxTableSockets = 6;
constexpr int kMaxLeds = 16;
constexpr int kMaxRampPts = 12;
constexpr int kMaxRamps = 2;
constexpr int kMaxGears = 3;
constexpr int kMaxMovingObstacles = 2;
constexpr int kMaxFlippers = 4;
constexpr int kDomeSegments = 24;

enum class BiomeId : uint8_t {
    ArcadeCrypt = 0,
    ClockworkFoundry,
    NeonCasino,
    VoidObservatory,
    CosmicCore,
    SunkenReactor,
    ObsidianVault,
    PlagueWarren,
    FrostSpire,
    EmberFurnace,
    Count
};

inline constexpr int kBiomeCount = static_cast<int>(BiomeId::Count);

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct GearHazardDef {
    Vec2 centerPx{};
    float radiusPx = 13.0f;
    float angularVelRadPerSec = 3.2f;
    float tangentImpulseNs = 2.6f;
    float radialImpulseNs = 2.2f;
};

struct MovingObstacleDef {
    Vec2 startPx{};
    Vec2 endPx{};
    float radiusPx = 11.0f;
    float speedRadPerSec = 2.2f;
    float phaseOffset = 0.0f;
    float impulseNs = 3.2f;
    bool isAmber = true;
};

enum class RolloverRewardKind : uint8_t {
    DefensePostKick = 0,
    CoinJackpot,
    EmpowerSurge,
    MultiballFastLock
};

struct CubicBezier {
    Vec2 p0{};
    Vec2 p1{};
    Vec2 p2{};
    Vec2 p3{};
    int segments = kDomeSegments;
};

inline Vec2 evalCubicBezier(const CubicBezier& c, float t) {
    const float u = 1.0f - t;
    const float uu = u * u;
    const float tt = t * t;
    const float b0 = uu * u;
    const float b1 = 3.0f * uu * t;
    const float b2 = 3.0f * u * tt;
    const float b3 = tt * t;
    return {
        b0 * c.p0.x + b1 * c.p1.x + b2 * c.p2.x + b3 * c.p3.x,
        b0 * c.p0.y + b1 * c.p1.y + b2 * c.p2.y + b3 * c.p3.y
    };
}

struct WallPolyline {
    Vec2 pts[kMaxPolylinePts]{};
    int count = 0;
    bool closed = false;
    bool retractInBoss = false;
};

struct OneWayGateDef {
    Vec2 a{};
    Vec2 b{};
    float passMaxVx = 0.0f;
};

struct FlipperDef {
    Vec2 pivotPx{};
    float lengthPx = 40.0f;
    float restAngleRad = 0.44f;
    float activeAngleRad = -0.52f;
    bool isRight = false;
};

struct BumperDef {
    Vec2 posPx{};
    float radiusPx = 13.0f;
    bool isAmber = false;
};

struct SlingshotDef {
    Vec2 vertsPx[3]{};
    Vec2 kickerA{};
    Vec2 kickerB{};
    Vec2 kickerNormal{};
    bool isRight = false;
};

struct SpinnerDef {
    Vec2 centerPx{};
    float halfW = 10.0f;
    float halfH = 5.0f;
};

struct RolloverDef {
    Vec2 centerPx{};
    float halfW = 8.0f;
    float halfH = 7.0f;
    Vec2 ledPosPx{};
};

struct DropTargetDef {
    Vec2 centerPx{};
    float halfW = 3.5f;
    float halfH = 8.0f;
    float angleRad = 0.0f;
    Vec2 normal{};
};

struct PostDef {
    Vec2 posPx{};
    float radiusPx = 3.0f;
    bool isBrass = true;
};

enum class HoleKind : uint8_t {
    Shop = 0,
    Battle,
    Multiball,
    Secret,
    Dive,
    Overcharge,
    Bounty,
    Warp
};

struct HoleDef {
    Vec2 posPx{};
    float radiusPx = 8.5f;
    HoleKind kind = HoleKind::Shop;
    float ejectVxMps = 0.0f;
    float ejectVyMps = 13.7f;
    Vec2 gateA{};
    Vec2 gateB{};
    bool startsLocked = true;
};

struct WireformRampDef {
    bool enabled = false;
    Vec2 entryCenterPx{};
    float entryHalfW = 10.0f;
    float entryHalfH = 6.0f;
    float minEntryVyMps = -3.8f;
    float exitVxMps = 0.25f;
    float exitVyMps = 6.2f;
    Vec2 pts[kMaxRampPts]{};
    int ptCount = 0;
};

inline float wireformRampLengthPx(const WireformRampDef& r) {
    float total = 0.0f;
    for (int i = 0; i + 1 < r.ptCount; ++i) {
        total += std::hypot(r.pts[i + 1].x - r.pts[i].x, r.pts[i + 1].y - r.pts[i].y);
    }
    return (total > 1.0f) ? total : 1.0f;
}

inline Vec2 evalWireformRamp(const WireformRampDef& r, float u) {
    if (r.ptCount <= 0) return {};
    if (u <= 0.0f || r.ptCount == 1) return r.pts[0];
    if (u >= 1.0f) return r.pts[r.ptCount - 1];
    const float target = u * wireformRampLengthPx(r);
    float accum = 0.0f;
    for (int i = 0; i + 1 < r.ptCount; ++i) {
        const float dx = r.pts[i + 1].x - r.pts[i].x;
        const float dy = r.pts[i + 1].y - r.pts[i].y;
        const float seg = std::hypot(dx, dy);
        if (accum + seg >= target && seg > 0.0001f) {
            const float f = (target - accum) / seg;
            return {r.pts[i].x + dx * f, r.pts[i].y + dy * f};
        }
        accum += seg;
    }
    return r.pts[r.ptCount - 1];
}

enum class LedRole : uint8_t {
    ComboLadder = 0,
    ShopAlcove,
    MultiballAlcove,
    RampEntry,
    SpinnerLane,
    BallSaveShield,
    DropProgress
};

enum class BossArenaStyle : uint8_t {
    CleanOpen = 0,
    OuterBumpers,
    GearArena,
    GrandArena
};

struct TableDef {
    BiomeId biomeId = BiomeId::ArcadeCrypt;
    const char* tableName = "ARCADE CRYPT";
    float baseGravityScale = 1.0f;
    BossArenaStyle bossArenaStyle = BossArenaStyle::CleanOpen;

    int boardW = 260;
    int boardH = 380;
    float centerlineX = 119.0f;
    float drainYPx = 376.0f;

    Vec2 plungerSpawnPx{245.0f, 344.0f};
    Vec2 kickoutSpawnPx{119.0f, 94.0f};
    float shooterFloorYPx = 354.0f;
    float shooterLaneMinXPx = 236.0f;
    float shooterLaneMaxXPx = 254.0f;
    float shooterExitXPx = 231.0f;
    float plungerZoneMinYPx = 300.0f;

    CubicBezier dome{};
    float leftWallXPx = 6.0f;
    float rightPlayfieldXPx = 232.0f;
    float dividerCenterXPx = 234.0f;
    float dividerTopYPx = 54.0f;
    float wallShoulderYPx = 56.0f;
    float funnelTopYPx = 326.0f;
    float drainLeftXPx = 92.0f;
    float drainRightXPx = 146.0f;

    WallPolyline walls[kMaxWallPolylines]{};
    int wallCount = 0;

    OneWayGateDef oneWayGate{};
    FlipperDef leftFlipper{};
    FlipperDef rightFlipper{};

    BumperDef bumpers[kMaxBumpers]{};
    int bumperCount = 0;

    SlingshotDef slingshots[kMaxSlingshots]{};
    int slingshotCount = 0;

    SpinnerDef spinner{};
    WireformRampDef ramps[kMaxRamps]{};
    int rampCount = 0;

    int upperFlipperCount = 0;
    FlipperDef upperFlippers[2]{};

    GearHazardDef gears[kMaxGears]{};
    int gearCount = 0;

    MovingObstacleDef movingObstacles[kMaxMovingObstacles]{};
    int movingObstacleCount = 0;

    RolloverRewardKind rolloverReward = RolloverRewardKind::DefensePostKick;

    bool hasWarpPair = false;
    Vec2 warpA{};
    Vec2 warpB{};
    float warpRadiusPx = 12.0f;

    RolloverDef rollovers[kMaxRollovers]{};
    int rolloverCount = 0;

    DropTargetDef dropTargets[kMaxDropTargets]{};
    int dropTargetCount = 0;

    PostDef posts[kMaxPosts]{};
    int postCount = 0;

    Vec2 centerPostPosPx{119.0f, 346.0f};
    float centerPostRadiusPx = 4.5f;
    Vec2 kickbackCenterPx{17.5f, 302.0f};
    float kickbackHalfW = 11.5f;
    float kickbackHalfH = 14.0f;

    HoleDef holes[kMaxHoles]{};
    int holeCount = 0;

    Vec2 sockets[kMaxTableSockets]{};
    int socketCount = 0;

    Vec2 leds[kMaxLeds]{};
    LedRole ledRoles[kMaxLeds]{};
    uint8_t ledArgs[kMaxLeds]{};
    int ledCount = 0;
};

const char* biomeName(BiomeId id);
const char* biomeShortName(BiomeId id);
bool isStandardActBiome(BiomeId id);
BiomeId biomeForFloor(int floorNum);
const TableDef& getTableForBiome(BiomeId id);
const TableDef& getArcadeCryptTable();
const char* floorVariantTag(BiomeId id, int floorInAct, uint8_t variantSeed);
TableDef buildFloorTable(BiomeId id, int floorInAct, uint8_t variantSeed, const char** outTag = nullptr,
                         uint32_t runSeed = 0u, int floorNum = 0);
TableDef buildVaultLockTable();
TableDef buildSiegeArenaTable();
TableDef buildGauntletTable();

namespace detail {
TableDef makeBaseCabinetCore(BiomeId id, const char* name, int boardH = 380);
void addTopLeftPocket(TableDef& t, HoleKind kind, bool startsLocked = true);
void addTopRightPocket(TableDef& t, HoleKind kind, bool startsLocked = true);
void addSidePocket(TableDef& t, bool isRight, float centerY, HoleKind kind, bool startsLocked = true);
void addUpperFlipperWithGuide(TableDef& t, bool isRight, float pivotY, float lengthPx = 30.0f);
void setCryptRightRamp(WireformRampDef& r, int boardH = 380);
void setLeftOrbitRamp(WireformRampDef& r, float entryX, float entryY, float minVy, int boardH = 380);
void setStandardLeds(TableDef& t, Vec2 rampLed, Vec2 spinnerLed);
TableDef buildArcadeCryptTable();
TableDef buildClockworkFoundryTable();
TableDef buildNeonCasinoTable();
TableDef buildVoidObservatoryTable();
TableDef buildCosmicCoreTable();
TableDef buildSunkenReactorTable();
TableDef buildObsidianVaultTable();
TableDef buildPlagueWarrenTable();
TableDef buildFrostSpireTable();
TableDef buildEmberFurnaceTable();
}

}
