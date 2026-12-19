#include "data/tables_data.h"

#include <algorithm>
#include <cmath>

namespace data {
namespace detail {

void setCryptRightRamp(WireformRampDef& r) {
    r.enabled = true; r.entryCenterPx = {220.0f, 126.0f};
    r.entryHalfW = 10.0f; r.entryHalfH = 6.0f;
    r.minEntryVyMps = -3.8f; r.exitVxMps = 0.25f; r.exitVyMps = 6.2f;
    r.ptCount = 10;
    r.pts[0] = {220.0f, 124.0f}; r.pts[1] = {220.0f, 84.0f};
    r.pts[2] = {214.0f, 48.0f};  r.pts[3] = {184.0f, 38.0f};
    r.pts[4] = {154.0f, 54.0f};  r.pts[5] = {146.0f, 98.0f};
    r.pts[6] = {120.0f, 148.0f}; r.pts[7] = {78.0f, 188.0f};
    r.pts[8] = {44.0f, 228.0f};  r.pts[9] = {40.5f, 276.0f};
}

void setLeftOrbitRamp(WireformRampDef& r, float entryX, float entryY, float minVy) {
    r.enabled = true; r.entryCenterPx = {entryX, entryY};
    r.entryHalfW = 10.0f; r.entryHalfH = 6.0f;
    r.minEntryVyMps = minVy; r.exitVxMps = -0.25f; r.exitVyMps = 6.2f;
    r.ptCount = 10;
    r.pts[0] = {entryX, entryY - 2.0f}; r.pts[1] = {20.0f, 118.0f};
    r.pts[2] = {24.0f, 72.0f};         r.pts[3] = {54.0f, 42.0f};
    r.pts[4] = {104.0f, 50.0f};        r.pts[5] = {134.0f, 102.0f};
    r.pts[6] = {166.0f, 154.0f};       r.pts[7] = {196.0f, 198.0f};
    r.pts[8] = {204.0f, 232.0f};       r.pts[9] = {204.0f, 276.0f};
}

static Vec2 holeLedPos(const TableDef& t, int holeIdx) {
    if (holeIdx >= t.holeCount) return {119.0f, 108.0f};
    const auto& h = t.holes[holeIdx];
    const float dx = t.centerlineX - h.posPx.x;
    const float dy = 20.0f;
    const float len = std::max(1.0f, std::hypot(dx, dy));
    return {h.posPx.x + (dx / len) * 20.0f, std::min(300.0f, h.posPx.y + 24.0f)};
}

void setStandardLeds(TableDef& t, Vec2 rampLed, Vec2 spinnerLed) {
    t.ledCount = 12;
    t.leds[0] = {119.0f, 298.0f}; t.ledRoles[0] = LedRole::ComboLadder;     t.ledArgs[0] = 2;
    t.leds[1] = {119.0f, 286.0f}; t.ledRoles[1] = LedRole::ComboLadder;     t.ledArgs[1] = 4;
    t.leds[2] = {119.0f, 242.0f}; t.ledRoles[2] = LedRole::ComboLadder;     t.ledArgs[2] = 6;
    t.leds[3] = {119.0f, 192.0f}; t.ledRoles[3] = LedRole::ComboLadder;     t.ledArgs[3] = 8;
    t.leds[4] = holeLedPos(t, 0); t.ledRoles[4] = LedRole::ShopAlcove;      t.ledArgs[4] = 0;
    t.leds[5] = holeLedPos(t, 1); t.ledRoles[5] = LedRole::MultiballAlcove; t.ledArgs[5] = 1;
    t.leds[6] = rampLed;          t.ledRoles[6] = LedRole::RampEntry;       t.ledArgs[6] = 0;
    t.leds[7] = spinnerLed;       t.ledRoles[7] = LedRole::SpinnerLane;     t.ledArgs[7] = 0;
    t.leds[8] = {119.0f, 344.0f}; t.ledRoles[8] = LedRole::BallSaveShield;  t.ledArgs[8] = 0;
    for (int i = 0; i < 3; ++i) {
        t.leds[9 + i] = {t.dropTargets[i].centerPx.x + t.dropTargets[i].normal.x * 15.0f,
                         t.dropTargets[i].centerPx.y + t.dropTargets[i].normal.y * 15.0f};
        t.ledRoles[9 + i] = LedRole::DropProgress;
        t.ledArgs[9 + i] = static_cast<uint8_t>(i);
    }
}

TableDef makeBaseCabinetCore(BiomeId id, const char* name) {
    TableDef t{};
    t.biomeId = id;
    t.tableName = name;
    t.dome = { {6.0f, 56.0f}, {6.0f, -12.0f}, {254.0f, -12.0f}, {254.0f, 56.0f}, kDomeSegments };

    t.walls[0].count = 2; t.walls[0].pts[0] = {81.0f, 56.0f};  t.walls[0].pts[1] = {81.0f, 78.0f};
    t.walls[1].count = 2; t.walls[1].pts[0] = {106.0f, 54.0f}; t.walls[1].pts[1] = {106.0f, 78.0f};
    t.walls[2].count = 2; t.walls[2].pts[0] = {132.0f, 54.0f}; t.walls[2].pts[1] = {132.0f, 78.0f};
    t.walls[3].count = 2; t.walls[3].pts[0] = {157.0f, 56.0f}; t.walls[3].pts[1] = {157.0f, 78.0f};
    t.walls[4].count = 3;
    t.walls[4].pts[0] = {29.0f, 258.0f}; t.walls[4].pts[1] = {29.0f, 307.5f}; t.walls[4].pts[2] = {69.0f, 329.2f};
    t.walls[5].count = 4;
    t.walls[5].pts[0] = {232.0f, 250.0f}; t.walls[5].pts[1] = {220.0f, 270.0f};
    t.walls[5].pts[2] = {220.0f, 301.5f}; t.walls[5].pts[3] = {169.0f, 329.2f};
    t.wallCount = 6;

    t.oneWayGate = { {234.0f, 24.0f}, {234.0f, 54.0f}, 0.0f };
    t.rolloverCount = 3;
    t.rollovers[0] = { {93.5f, 66.0f}, 8.0f, 7.0f, {93.5f, 44.0f} };
    t.rollovers[1] = { {119.0f, 66.0f}, 8.0f, 7.0f, {119.0f, 44.0f} };
    t.rollovers[2] = { {144.5f, 66.0f}, 8.0f, 7.0f, {144.5f, 44.0f} };

    // Slightly extended reach (42.5px) narrows the raw SDTM gap for aimed shots & cradling
    t.leftFlipper = { {70.0f, 336.0f}, 42.5f, 0.44f, -0.58f, false };
    t.rightFlipper = { {168.0f, 336.0f}, 42.5f, -0.44f, 0.58f, true };

    t.slingshotCount = 2;
    t.slingshots[0] = {
        { {52.0f, 258.0f}, {52.0f, 291.0f}, {73.0f, 297.0f} },
        {52.0f, 258.0f}, {73.0f, 297.0f}, {0.56f, -0.8285f}, false
    };
    t.slingshots[1] = {
        { {186.0f, 258.0f}, {186.0f, 291.0f}, {165.0f, 297.0f} },
        {186.0f, 258.0f}, {165.0f, 297.0f}, {-0.56f, -0.8285f}, true
    };

    t.postCount = 2;
    t.posts[0] = { {29.0f, 258.0f}, 3.0f, true };
    t.posts[1] = { {220.0f, 270.0f}, 3.0f, true };
    return t;
}

void addTopLeftPocket(TableDef& t, HoleKind kind, bool startsLocked) {
    // 20-deg roof slope + 23-deg closed gate slope prevent top-ledge & mouth ball traps
    if (t.wallCount < kMaxWallPolylines) {
        auto& w = t.walls[t.wallCount++];
        w.count = 4;
        w.pts[0] = {30.0f, 126.0f}; w.pts[1] = {30.0f, 56.0f};
        w.pts[2] = {58.0f, 66.0f};  w.pts[3] = {58.0f, 90.0f};
    }
    if (t.postCount + 2 <= kMaxPosts) {
        t.posts[t.postCount++] = { {30.0f, 126.0f}, 2.0f, false };
        t.posts[t.postCount++] = { {58.0f, 90.0f}, 2.0f, true };
    }
    if (t.holeCount < kMaxHoles) {
        t.holes[t.holeCount++] = { {44.0f, 79.0f}, 8.5f, kind, 3.0f, 13.5f, {30.0f, 102.0f}, {58.0f, 90.0f}, startsLocked };
    }
}

void addTopRightPocket(TableDef& t, HoleKind kind, bool startsLocked) {
    if (t.wallCount < kMaxWallPolylines) {
        auto& w = t.walls[t.wallCount++];
        w.count = 4;
        w.pts[0] = {208.0f, 126.0f}; w.pts[1] = {208.0f, 56.0f};
        w.pts[2] = {180.0f, 66.0f};  w.pts[3] = {180.0f, 90.0f};
    }
    if (t.postCount + 2 <= kMaxPosts) {
        t.posts[t.postCount++] = { {208.0f, 126.0f}, 2.0f, false };
        t.posts[t.postCount++] = { {180.0f, 90.0f}, 2.0f, true };
    }
    if (t.holeCount < kMaxHoles) {
        t.holes[t.holeCount++] = { {194.0f, 79.0f}, 8.5f, kind, -3.0f, 13.5f, {180.0f, 90.0f}, {208.0f, 102.0f}, startsLocked };
    }
}

void addSidePocket(TableDef& t, bool isRight, float centerY, HoleKind kind, bool startsLocked) {
    // 21-deg downward roof and 19-deg gate eliminate flat horizontal ball-trap shelves
    const float wallX = isRight ? 232.0f : 6.0f;
    const float innerX = isRight ? 198.0f : 40.0f;
    const float holeX = isRight ? 215.0f : 23.0f;
    const float roofOuterY = centerY - 25.0f;
    const float roofInnerY = centerY - 12.0f;
    const float mouthInnerY = centerY + 8.0f;
    const float mouthOuterY = centerY + 20.0f;
    if (t.wallCount < kMaxWallPolylines) {
        auto& w = t.walls[t.wallCount++];
        w.count = 3;
        w.pts[0] = {wallX, roofOuterY};
        w.pts[1] = {innerX, roofInnerY};
        w.pts[2] = {innerX, mouthInnerY};
    }
    if (t.postCount < kMaxPosts) {
        t.posts[t.postCount++] = { {innerX, mouthInnerY}, 2.0f, true };
    }
    if (t.holeCount < kMaxHoles) {
        const Vec2 gA = isRight ? Vec2{innerX, mouthInnerY} : Vec2{wallX, mouthOuterY};
        const Vec2 gB = isRight ? Vec2{wallX, mouthOuterY} : Vec2{innerX, mouthInnerY};
        t.holes[t.holeCount++] = { {holeX, centerY - 1.0f}, 8.5f, kind,
                                   isRight ? -4.8f : 4.8f, 11.2f, gA, gB, startsLocked };
    }
}

void addUpperFlipperWithGuide(TableDef& t, bool isRight, float pivotY, float lengthPx) {
    // Pivot sits 11px off outer wall (<14px ball diameter) with a flush 24-deg feed rail + rear bevel
    const float wallX = isRight ? 232.0f : 6.0f;
    const float pivotX = isRight ? 221.0f : 17.0f;
    const float backX = isRight ? 224.0f : 14.0f;
    if (t.wallCount < kMaxWallPolylines) {
        auto& w = t.walls[t.wallCount++];
        w.count = 2;
        w.pts[0] = {wallX, pivotY - 11.2f};
        w.pts[1] = {pivotX, pivotY - 6.2f};
    }
    if (t.wallCount < kMaxWallPolylines) {
        auto& w = t.walls[t.wallCount++];
        w.count = 2;
        w.pts[0] = {wallX, pivotY + 13.0f};
        w.pts[1] = {backX, pivotY + 6.5f};
    }
    t.hasUpperFlipper = true;
    t.upperFlipper = { {pivotX, pivotY}, lengthPx,
                       isRight ? -0.42f : 0.42f,
                       isRight ? 0.56f : -0.56f, isRight };
}

TableDef buildArcadeCryptTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::ArcadeCrypt, "ARCADE CRYPT");
    detail::addTopLeftPocket(t, HoleKind::Shop, true);
    detail::addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 148.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 156.0f};
    t.walls[t.wallCount].pts[2] = {24.0f, 220.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 232.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 162.0f}; t.walls[t.wallCount].pts[1] = {223.0f, 176.0f};
    t.walls[t.wallCount].pts[2] = {226.0f, 212.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 224.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.5f, 166.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[1] = { {23.0f, 186.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[2] = { {25.5f, 206.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };

    t.bumperCount = 3;
    t.bumpers[0] = { {86.0f, 122.0f}, 13.0f, false };
    t.bumpers[1] = { {152.0f, 122.0f}, 13.0f, false };
    t.bumpers[2] = { {113.0f, 168.0f}, 13.0f, true };

    t.spinner = { {18.0f, 106.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    detail::setCryptRightRamp(t.ramps[0]);

    t.socketCount = 6;
    t.sockets[0] = {52.0f, 152.0f};  t.sockets[1] = {186.0f, 152.0f};
    t.sockets[2] = {66.0f, 212.0f};  t.sockets[3] = {119.0f, 214.0f};
    t.sockets[4] = {172.0f, 212.0f}; t.sockets[5] = {119.0f, 266.0f};
    detail::setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 126.0f});
    return t;
}

TableDef buildClockworkFoundryTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::ClockworkFoundry, "CLOCKWORK FOUNDRY");
    detail::addTopLeftPocket(t, HoleKind::Shop, true);
    detail::addSidePocket(t, true, 160.0f, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 174.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 182.0f};
    t.walls[t.wallCount].pts[2] = {24.0f, 236.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 246.0f};
    ++t.wallCount;

    detail::addUpperFlipperWithGuide(t, true, 224.0f, 30.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {21.0f, 188.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };
    t.dropTargets[1] = { {23.5f, 208.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };
    t.dropTargets[2] = { {26.0f, 228.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {94.0f, 114.0f}, 13.0f, true };
    t.bumpers[1] = { {144.0f, 114.0f}, 13.0f, true };

    t.gearCount = 2;
    t.gears[0] = { {66.0f, 168.0f}, 13.0f, 3.6f, 2.8f, 2.2f };
    t.gears[1] = { {162.0f, 174.0f}, 13.0f, -3.6f, 2.8f, 2.2f };

    t.spinner = { {218.0f, 110.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    detail::setLeftOrbitRamp(t.ramps[0], 24.0f, 152.0f, -3.4f);

    t.socketCount = 6;
    t.sockets[0] = {119.0f, 92.0f};  t.sockets[1] = {119.0f, 142.0f};
    t.sockets[2] = {119.0f, 198.0f}; t.sockets[3] = {66.0f, 228.0f};
    t.sockets[4] = {158.0f, 228.0f}; t.sockets[5] = {119.0f, 258.0f};
    detail::setStandardLeds(t, {24.0f, 166.0f}, {218.0f, 130.0f});
    return t;
}

TableDef buildNeonCasinoTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::NeonCasino, "NEON CASINO");
    detail::addSidePocket(t, false, 194.0f, HoleKind::Shop, true);
    detail::addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 162.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 170.0f};
    t.walls[t.wallCount].pts[2] = {216.0f, 224.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 236.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {214.0f, 176.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[1] = { {212.0f, 196.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[2] = { {210.0f, 216.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };

    t.bumperCount = 4;
    t.bumpers[0] = { {119.0f, 104.0f}, 13.0f, true };
    t.bumpers[1] = { {82.0f, 140.0f}, 13.0f, false };
    t.bumpers[2] = { {156.0f, 140.0f}, 13.0f, false };
    t.bumpers[3] = { {119.0f, 176.0f}, 13.0f, true };

    t.spinner = { {18.0f, 148.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    detail::setCryptRightRamp(t.ramps[0]);
    t.ramps[0].entryCenterPx = {218.0f, 126.0f};
    t.ramps[0].pts[0] = {218.0f, 124.0f};
    detail::setLeftOrbitRamp(t.ramps[1], 20.0f, 126.0f, -3.6f);

    t.socketCount = 6;
    t.sockets[0] = {72.0f, 184.0f};  t.sockets[1] = {188.0f, 178.0f};
    t.sockets[2] = {72.0f, 224.0f};  t.sockets[3] = {119.0f, 218.0f};
    t.sockets[4] = {166.0f, 218.0f}; t.sockets[5] = {119.0f, 266.0f};
    detail::setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 166.0f});
    return t;
}

TableDef buildVoidObservatoryTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::VoidObservatory, "VOID OBSERVATORY");
    t.baseGravityScale = 0.84f;
    detail::addTopLeftPocket(t, HoleKind::Shop, true);
    detail::addSidePocket(t, true, 174.0f, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 158.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 166.0f};
    t.walls[t.wallCount].pts[2] = {24.0f, 224.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 236.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {232.0f, 206.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 222.0f};
    t.walls[t.wallCount].pts[2] = {232.0f, 236.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.5f, 174.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[1] = { {23.0f, 194.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[2] = { {25.5f, 214.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };

    t.bumperCount = 4;
    t.bumpers[0] = { {119.0f, 108.0f}, 13.0f, false };
    t.bumpers[1] = { {78.0f, 148.0f}, 13.0f, true };
    t.bumpers[2] = { {160.0f, 148.0f}, 13.0f, true };
    t.bumpers[3] = { {119.0f, 188.0f}, 13.0f, false };

    t.hasWarpPair = true;
    t.warpA = {200.0f, 228.0f};
    t.warpB = {44.0f, 132.0f};
    t.warpRadiusPx = 12.0f;

    t.spinner = { {18.0f, 150.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    WireformRampDef& r = t.ramps[0];
    r.enabled = true;
    r.entryCenterPx = {218.0f, 124.0f};
    r.entryHalfW = 10.0f; r.entryHalfH = 6.0f;
    r.minEntryVyMps = -3.6f; r.exitVxMps = 0.25f; r.exitVyMps = 6.0f;
    r.ptCount = 10;
    r.pts[0] = {218.0f, 122.0f}; r.pts[1] = {218.0f, 84.0f};
    r.pts[2] = {206.0f, 46.0f};  r.pts[3] = {146.0f, 36.0f};
    r.pts[4] = {82.0f, 46.0f};   r.pts[5] = {48.0f, 88.0f};
    r.pts[6] = {72.0f, 152.0f};  r.pts[7] = {128.0f, 198.0f};
    r.pts[8] = {82.0f, 238.0f};  r.pts[9] = {40.5f, 276.0f};

    t.socketCount = 6;
    t.sockets[0] = {46.0f, 178.0f};  t.sockets[1] = {184.0f, 114.0f};
    t.sockets[2] = {74.0f, 224.0f};  t.sockets[3] = {119.0f, 232.0f};
    t.sockets[4] = {162.0f, 224.0f}; t.sockets[5] = {119.0f, 272.0f};
    detail::setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 134.0f});
    return t;
}

} // namespace detail
} // namespace data

