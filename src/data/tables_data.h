#pragma once

#include <cmath>
#include <cstdint>

namespace data {

constexpr int kMaxWallPolylines = 12;
constexpr int kMaxPolylinePts = 12;
constexpr int kMaxBumpers = 4;
constexpr int kMaxSlingshots = 2;
constexpr int kMaxHoles = 6;
constexpr int kMaxRollovers = 3;
constexpr int kMaxDropTargets = 3;
constexpr int kMaxPosts = 8;
constexpr int kMaxTableSockets = 6;
constexpr int kMaxLeds = 16;
constexpr int kMaxRampPts = 12;
constexpr int kDomeSegments = 24;

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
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
    Dive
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

struct TableDef {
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
    WireformRampDef ramp{};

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

inline TableDef buildArcadeCryptTable() {
    TableDef t{};
    t.dome = { {6.0f, 56.0f}, {6.0f, -12.0f}, {254.0f, -12.0f}, {254.0f, 56.0f}, kDomeSegments };

    t.wallCount = 10;
    // Left orbit inner guide + Upper-Left Alcove U-pocket
    t.walls[0].count = 4;
    t.walls[0].pts[0] = {30.0f, 128.0f};
    t.walls[0].pts[1] = {30.0f, 62.0f};
    t.walls[0].pts[2] = {58.0f, 62.0f};
    t.walls[0].pts[3] = {58.0f, 92.0f};
    // Right orbit inner guide + Upper-Right Alcove U-pocket
    t.walls[1].count = 4;
    t.walls[1].pts[0] = {208.0f, 124.0f};
    t.walls[1].pts[1] = {208.0f, 62.0f};
    t.walls[1].pts[2] = {180.0f, 62.0f};
    t.walls[1].pts[3] = {180.0f, 92.0f};
    // Top 3-lane rollover outer cheeks and inner guide fins
    t.walls[2].count = 2;
    t.walls[2].pts[0] = {81.0f, 56.0f};
    t.walls[2].pts[1] = {81.0f, 78.0f};
    t.walls[3].count = 2;
    t.walls[3].pts[0] = {106.0f, 54.0f};
    t.walls[3].pts[1] = {106.0f, 78.0f};
    t.walls[4].count = 2;
    t.walls[4].pts[0] = {132.0f, 54.0f};
    t.walls[4].pts[1] = {132.0f, 78.0f};
    t.walls[5].count = 2;
    t.walls[5].pts[0] = {157.0f, 56.0f};
    t.walls[5].pts[1] = {157.0f, 78.0f};
    // Mid-left drop-target backing bank (flush with left wall x=6)
    t.walls[6].count = 4;
    t.walls[6].pts[0] = {6.0f, 148.0f};
    t.walls[6].pts[1] = {16.0f, 156.0f};
    t.walls[6].pts[2] = {24.0f, 220.0f};
    t.walls[6].pts[3] = {6.0f, 232.0f};
    // Mid-right rebound bank (staggered slightly to break SDTM drops)
    t.walls[7].count = 4;
    t.walls[7].pts[0] = {232.0f, 162.0f};
    t.walls[7].pts[1] = {223.0f, 176.0f};
    t.walls[7].pts[2] = {226.0f, 212.0f};
    t.walls[7].pts[3] = {232.0f, 224.0f};
    // Left outlane divider & tangent inlane rail feeding left flipper top edge
    t.walls[8].count = 3;
    t.walls[8].pts[0] = {29.0f, 258.0f};
    t.walls[8].pts[1] = {29.0f, 307.5f};
    t.walls[8].pts[2] = {69.0f, 329.2f};
    // Right side deflector & tangent inlane rail feeding right flipper top edge
    t.walls[9].count = 4;
    t.walls[9].pts[0] = {232.0f, 250.0f};
    t.walls[9].pts[1] = {220.0f, 270.0f};
    t.walls[9].pts[2] = {220.0f, 301.5f};
    t.walls[9].pts[3] = {169.0f, 329.2f};

    t.oneWayGate = { {234.0f, 24.0f}, {234.0f, 54.0f}, 0.0f };

    t.rolloverCount = 3;
    t.rollovers[0] = { {93.5f, 66.0f}, 8.0f, 7.0f, {93.5f, 44.0f} };
    t.rollovers[1] = { {119.0f, 66.0f}, 8.0f, 7.0f, {119.0f, 44.0f} };
    t.rollovers[2] = { {144.5f, 66.0f}, 8.0f, 7.0f, {144.5f, 44.0f} };

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.5f, 166.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[1] = { {23.0f, 186.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[2] = { {25.5f, 206.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };

    t.holeCount = 2;
    t.holes[0] = { {44.0f, 77.0f}, 8.5f, HoleKind::Shop, 2.8f, 13.7f, {30.0f, 96.0f}, {58.0f, 92.0f}, true };
    t.holes[1] = { {194.0f, 77.0f}, 8.5f, HoleKind::Multiball, -2.8f, 13.7f, {180.0f, 92.0f}, {208.0f, 96.0f}, true };

    t.leftFlipper = { {70.0f, 336.0f}, 40.0f, 0.44f, -0.58f, false };
    t.rightFlipper = { {168.0f, 336.0f}, 40.0f, -0.44f, 0.58f, true };

    t.bumperCount = 3;
    t.bumpers[0] = { {86.0f, 122.0f}, 13.0f, false };
    t.bumpers[1] = { {152.0f, 122.0f}, 13.0f, false };
    t.bumpers[2] = { {113.0f, 168.0f}, 13.0f, true };

    t.slingshotCount = 2;
    t.slingshots[0] = {
        { {52.0f, 258.0f}, {52.0f, 291.0f}, {73.0f, 297.0f} },
        {52.0f, 258.0f}, {73.0f, 297.0f}, {0.56f, -0.8285f}, false
    };
    t.slingshots[1] = {
        { {186.0f, 258.0f}, {186.0f, 291.0f}, {165.0f, 297.0f} },
        {186.0f, 258.0f}, {165.0f, 297.0f}, {-0.56f, -0.8285f}, true
    };

    t.spinner = { {18.0f, 106.0f}, 10.0f, 5.0f };

    // Elevated overhead wireform ramp: climbs right orbit, sweeps over playfield, feeds left inlane
    t.ramp.enabled = true;
    t.ramp.entryCenterPx = {220.0f, 126.0f};
    t.ramp.entryHalfW = 10.0f;
    t.ramp.entryHalfH = 6.0f;
    t.ramp.minEntryVyMps = -3.8f;
    t.ramp.exitVxMps = 0.25f;
    t.ramp.exitVyMps = 6.2f;
    t.ramp.ptCount = 10;
    t.ramp.pts[0] = {220.0f, 124.0f};
    t.ramp.pts[1] = {220.0f, 84.0f};
    t.ramp.pts[2] = {214.0f, 48.0f};
    t.ramp.pts[3] = {184.0f, 38.0f};
    t.ramp.pts[4] = {154.0f, 54.0f};
    t.ramp.pts[5] = {146.0f, 98.0f};
    t.ramp.pts[6] = {120.0f, 148.0f};
    t.ramp.pts[7] = {78.0f, 188.0f};
    t.ramp.pts[8] = {44.0f, 228.0f};
    t.ramp.pts[9] = {40.5f, 276.0f};

    t.postCount = 6;
    t.posts[0] = { {29.0f, 258.0f}, 3.0f, true };
    t.posts[1] = { {220.0f, 270.0f}, 3.0f, true };
    t.posts[2] = { {30.0f, 128.0f}, 2.0f, false };
    t.posts[3] = { {208.0f, 124.0f}, 2.0f, false };
    t.posts[4] = { {58.0f, 92.0f}, 2.0f, true };
    t.posts[5] = { {180.0f, 92.0f}, 2.0f, true };

    // 6 spacious open mod-socket bays (Upper Flanks, Mid Basin, Lower Center)
    t.socketCount = 6;
    t.sockets[0] = {52.0f, 152.0f};
    t.sockets[1] = {186.0f, 152.0f};
    t.sockets[2] = {66.0f, 212.0f};
    t.sockets[3] = {119.0f, 214.0f};
    t.sockets[4] = {172.0f, 212.0f};
    t.sockets[5] = {119.0f, 266.0f};

    // Purpose-driven board LEDs (zero random idle noise)
    t.ledCount = 12;
    t.leds[0] = {119.0f, 298.0f}; t.ledRoles[0] = LedRole::ComboLadder;     t.ledArgs[0] = 2;
    t.leds[1] = {119.0f, 286.0f}; t.ledRoles[1] = LedRole::ComboLadder;     t.ledArgs[1] = 4;
    t.leds[2] = {119.0f, 242.0f}; t.ledRoles[2] = LedRole::ComboLadder;     t.ledArgs[2] = 6;
    t.leds[3] = {119.0f, 192.0f}; t.ledRoles[3] = LedRole::ComboLadder;     t.ledArgs[3] = 8;
    t.leds[4] = {44.0f, 108.0f};  t.ledRoles[4] = LedRole::ShopAlcove;      t.ledArgs[4] = 0;
    t.leds[5] = {194.0f, 108.0f}; t.ledRoles[5] = LedRole::MultiballAlcove; t.ledArgs[5] = 1;
    t.leds[6] = {220.0f, 144.0f}; t.ledRoles[6] = LedRole::RampEntry;       t.ledArgs[6] = 0;
    t.leds[7] = {18.0f, 126.0f};  t.ledRoles[7] = LedRole::SpinnerLane;     t.ledArgs[7] = 0;
    t.leds[8] = {119.0f, 344.0f}; t.ledRoles[8] = LedRole::BallSaveShield;  t.ledArgs[8] = 0;
    t.leds[9] = {36.0f, 166.0f};  t.ledRoles[9] = LedRole::DropProgress;    t.ledArgs[9] = 0;
    t.leds[10] = {38.0f, 186.0f}; t.ledRoles[10] = LedRole::DropProgress;   t.ledArgs[10] = 1;
    t.leds[11] = {40.0f, 206.0f}; t.ledRoles[11] = LedRole::DropProgress;   t.ledArgs[11] = 2;

    return t;
}

inline const TableDef& getArcadeCryptTable() {
    static const TableDef kArcadeCrypt = buildArcadeCryptTable();
    return kArcadeCrypt;
}

} // namespace data
