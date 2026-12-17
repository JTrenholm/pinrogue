#pragma once

#include <cstdint>

namespace data {

constexpr int kMaxWallPolylines = 8;
constexpr int kMaxPolylinePts = 12;
constexpr int kMaxBumpers = 4;
constexpr int kMaxSlingshots = 2;
constexpr int kMaxHoles = 6;
constexpr int kMaxTableSockets = 6;
constexpr int kMaxLeds = 16;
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
    float restAngleRad = 0.45f;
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
    float halfW = 12.0f;
    float halfH = 5.0f;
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
    float radiusPx = 9.5f;
    HoleKind kind = HoleKind::Shop;
    float ejectVxMps = 0.0f;
    float ejectVyMps = 6.0f;
};

struct TableDef {
    int boardW = 260;
    int boardH = 380;
    float centerlineX = 119.0f;
    float drainYPx = 376.0f;

    Vec2 plungerSpawnPx{245.0f, 344.0f};
    float shooterFloorYPx = 352.0f;
    float shooterLaneMinXPx = 236.0f;
    float shooterLaneMaxXPx = 254.0f;
    float plungerZoneMinYPx = 310.0f;

    CubicBezier dome{};
    float leftWallXPx = 6.0f;
    float rightPlayfieldXPx = 232.0f;
    float dividerCenterXPx = 234.0f;
    float dividerTopYPx = 52.0f;
    float wallShoulderYPx = 54.0f;
    float funnelTopYPx = 336.0f;
    float drainLeftXPx = 82.0f;
    float drainRightXPx = 156.0f;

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

    HoleDef holes[kMaxHoles]{};
    int holeCount = 0;

    Vec2 sockets[kMaxTableSockets]{};
    int socketCount = 0;

    Vec2 leds[kMaxLeds]{};
    int ledCount = 0;
};

inline TableDef buildArcadeCryptTable() {
    TableDef t{};
    t.dome = { {6.0f, 54.0f}, {6.0f, -10.0f}, {254.0f, -10.0f}, {254.0f, 54.0f}, kDomeSegments };

    // Internal two-sided guide rails
    t.wallCount = 4;
    // Left orbit inner guide
    t.walls[0].count = 2;
    t.walls[0].pts[0] = {32.0f, 74.0f};
    t.walls[0].pts[1] = {32.0f, 134.0f};
    // Right orbit inner guide
    t.walls[1].count = 2;
    t.walls[1].pts[0] = {206.0f, 74.0f};
    t.walls[1].pts[1] = {206.0f, 134.0f};
    // Left outlane divider & angled inlane guide feeding onto left flipper
    t.walls[2].count = 3;
    t.walls[2].pts[0] = {28.0f, 258.0f};
    t.walls[2].pts[1] = {28.0f, 314.0f};
    t.walls[2].pts[2] = {67.0f, 334.0f};
    // Right outlane divider & angled inlane guide (symmetric across x=119)
    t.walls[3].count = 3;
    t.walls[3].pts[0] = {210.0f, 258.0f};
    t.walls[3].pts[1] = {210.0f, 314.0f};
    t.walls[3].pts[2] = {171.0f, 334.0f};

    t.oneWayGate = { {234.0f, 26.0f}, {234.0f, 52.0f}, 0.0f };

    t.leftFlipper = { {70.0f, 336.0f}, 40.0f, 0.45f, -0.52f, false };
    t.rightFlipper = { {168.0f, 336.0f}, 40.0f, -0.45f, 0.52f, true };

    t.bumperCount = 3;
    t.bumpers[0] = { {84.0f, 118.0f}, 13.0f, false };
    t.bumpers[1] = { {154.0f, 118.0f}, 13.0f, false };
    t.bumpers[2] = { {119.0f, 166.0f}, 13.0f, true };

    t.slingshotCount = 2;
    t.slingshots[0] = {
        { {47.0f, 263.0f}, {47.0f, 296.0f}, {68.0f, 300.0f} },
        {47.0f, 263.0f}, {68.0f, 300.0f}, {0.870f, -0.494f}, false
    };
    t.slingshots[1] = {
        { {191.0f, 263.0f}, {191.0f, 296.0f}, {170.0f, 300.0f} },
        {191.0f, 263.0f}, {170.0f, 300.0f}, {-0.870f, -0.494f}, true
    };

    t.spinner = { {19.0f, 112.0f}, 12.0f, 5.0f };

    t.holeCount = 5;
    t.holes[0] = { {46.0f, 152.0f}, 9.5f, HoleKind::Shop, 4.5f, 6.5f };
    t.holes[1] = { {192.0f, 152.0f}, 9.5f, HoleKind::Battle, -4.5f, 6.5f };
    t.holes[2] = { {46.0f, 226.0f}, 9.5f, HoleKind::Multiball, 6.0f, -5.0f };
    t.holes[3] = { {192.0f, 226.0f}, 9.5f, HoleKind::Secret, -6.0f, -5.0f };
    t.holes[4] = { {119.0f, 64.0f}, 9.5f, HoleKind::Dive, 1.8f, 8.0f };

    t.socketCount = 3;
    t.sockets[0] = {62.0f, 194.0f};
    t.sockets[1] = {176.0f, 194.0f};
    t.sockets[2] = {119.0f, 224.0f};

    t.ledCount = 12;
    t.leds[0] = {119.0f, 96.0f};
    t.leds[1] = {119.0f, 134.0f};
    t.leds[2] = {119.0f, 256.0f};
    t.leds[3] = {119.0f, 286.0f};
    t.leds[4] = {19.0f, 86.0f};
    t.leds[5] = {19.0f, 148.0f};
    t.leds[6] = {74.0f, 242.0f};
    t.leds[7] = {18.0f, 288.0f};
    t.leds[8] = {219.0f, 86.0f};
    t.leds[9] = {219.0f, 148.0f};
    t.leds[10] = {164.0f, 242.0f};
    t.leds[11] = {220.0f, 288.0f};

    return t;
}

inline const TableDef& getArcadeCryptTable() {
    static const TableDef kArcadeCrypt = buildArcadeCryptTable();
    return kArcadeCrypt;
}

} // namespace data
