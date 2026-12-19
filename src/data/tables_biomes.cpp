#include "data/tables_data.h"

#include <algorithm>
#include <cmath>

namespace data {
namespace detail {

void setCryptRightRamp(WireformRampDef& r, int boardH) {
    const float dy = static_cast<float>(boardH - 380);
    r.enabled = true; r.entryCenterPx = {220.0f, 126.0f};
    r.entryHalfW = 10.0f; r.entryHalfH = 6.0f;
    r.minEntryVyMps = -3.8f; r.exitVxMps = 0.25f; r.exitVyMps = 6.2f;
    r.ptCount = 10;
    r.pts[0] = {220.0f, 124.0f}; r.pts[1] = {220.0f, 84.0f};
    r.pts[2] = {214.0f, 48.0f};  r.pts[3] = {184.0f, 38.0f};
    r.pts[4] = {154.0f, 54.0f};  r.pts[5] = {146.0f, 98.0f};
    r.pts[6] = {120.0f, 148.0f + dy * 0.25f}; r.pts[7] = {78.0f, 188.0f + dy * 0.50f};
    r.pts[8] = {44.0f, 228.0f + dy * 0.80f};  r.pts[9] = {40.5f, 276.0f + dy};
}

void setLeftOrbitRamp(WireformRampDef& r, float entryX, float entryY, float minVy, int boardH) {
    const float dy = static_cast<float>(boardH - 380);
    r.enabled = true; r.entryCenterPx = {entryX, entryY};
    r.entryHalfW = 10.0f; r.entryHalfH = 6.0f;
    r.minEntryVyMps = minVy; r.exitVxMps = -0.25f; r.exitVyMps = 6.2f;
    r.ptCount = 10;
    r.pts[0] = {entryX, entryY - 2.0f}; r.pts[1] = {20.0f, 118.0f};
    r.pts[2] = {24.0f, 72.0f};         r.pts[3] = {54.0f, 42.0f};
    r.pts[4] = {104.0f, 50.0f};        r.pts[5] = {134.0f, 102.0f};
    r.pts[6] = {166.0f, 154.0f + dy * 0.25f}; r.pts[7] = {196.0f, 198.0f + dy * 0.55f};
    r.pts[8] = {204.0f, 232.0f + dy * 0.85f}; r.pts[9] = {204.0f, 276.0f + dy};
}

static Vec2 holeLedPos(const TableDef& t, int holeIdx) {
    if (holeIdx >= t.holeCount) return {119.0f, 108.0f};
    const auto& h = t.holes[holeIdx];
    const float dx = t.centerlineX - h.posPx.x;
    const float dy = 20.0f;
    const float len = std::max(1.0f, std::hypot(dx, dy));
    return {h.posPx.x + (dx / len) * 20.0f, std::min(static_cast<float>(t.boardH) - 80.0f, h.posPx.y + 24.0f)};
}

void setStandardLeds(TableDef& t, Vec2 rampLed, Vec2 spinnerLed) {
    const float dy = static_cast<float>(t.boardH - 380);
    t.ledCount = 12;
    t.leds[0] = {119.0f, 298.0f + dy};         t.ledRoles[0] = LedRole::ComboLadder;     t.ledArgs[0] = 2;
    t.leds[1] = {119.0f, 286.0f + dy};         t.ledRoles[1] = LedRole::ComboLadder;     t.ledArgs[1] = 4;
    t.leds[2] = {119.0f, 242.0f + dy * 0.65f}; t.ledRoles[2] = LedRole::ComboLadder;     t.ledArgs[2] = 6;
    t.leds[3] = {119.0f, 192.0f + dy * 0.30f}; t.ledRoles[3] = LedRole::ComboLadder;     t.ledArgs[3] = 8;
    t.leds[4] = holeLedPos(t, 0);              t.ledRoles[4] = LedRole::ShopAlcove;      t.ledArgs[4] = 0;
    t.leds[5] = holeLedPos(t, 1);              t.ledRoles[5] = LedRole::MultiballAlcove; t.ledArgs[5] = 1;
    t.leds[6] = rampLed;                       t.ledRoles[6] = LedRole::RampEntry;       t.ledArgs[6] = 0;
    t.leds[7] = spinnerLed;                    t.ledRoles[7] = LedRole::SpinnerLane;     t.ledArgs[7] = 0;
    t.leds[8] = {119.0f, 344.0f + dy};         t.ledRoles[8] = LedRole::BallSaveShield;  t.ledArgs[8] = 0;
    for (int i = 0; i < 3; ++i) {
        t.leds[9 + i] = {t.dropTargets[i].centerPx.x + t.dropTargets[i].normal.x * 15.0f,
                         t.dropTargets[i].centerPx.y + t.dropTargets[i].normal.y * 15.0f};
        t.ledRoles[9 + i] = LedRole::DropProgress;
        t.ledArgs[9 + i] = static_cast<uint8_t>(i);
    }
}

TableDef makeBaseCabinetCore(BiomeId id, const char* name, int boardH) {
    const float dy = static_cast<float>(boardH - 380);
    TableDef t{};
    t.biomeId = id;
    t.tableName = name;
    t.boardH = boardH;
    t.drainYPx = 376.0f + dy;
    t.plungerSpawnPx = {245.0f, 344.0f + dy};
    t.shooterFloorYPx = 354.0f + dy;
    t.plungerZoneMinYPx = 300.0f + dy;
    t.funnelTopYPx = 326.0f + dy;
    t.centerPostPosPx = {119.0f, 346.0f + dy};
    t.kickbackCenterPx = {17.5f, 302.0f + dy};
    t.dome = { {6.0f, 56.0f}, {6.0f, -12.0f}, {254.0f, -12.0f}, {254.0f, 56.0f}, kDomeSegments };

    t.walls[0].count = 2; t.walls[0].pts[0] = {81.0f, 56.0f};  t.walls[0].pts[1] = {81.0f, 78.0f};
    t.walls[1].count = 2; t.walls[1].pts[0] = {106.0f, 54.0f}; t.walls[1].pts[1] = {106.0f, 78.0f};
    t.walls[2].count = 2; t.walls[2].pts[0] = {132.0f, 54.0f}; t.walls[2].pts[1] = {132.0f, 78.0f};
    t.walls[3].count = 2; t.walls[3].pts[0] = {157.0f, 56.0f}; t.walls[3].pts[1] = {157.0f, 78.0f};
    t.walls[4].count = 3;
    t.walls[4].pts[0] = {29.0f, 258.0f + dy}; t.walls[4].pts[1] = {29.0f, 307.5f + dy}; t.walls[4].pts[2] = {69.0f, 329.2f + dy};
    t.walls[5].count = 4;
    t.walls[5].pts[0] = {232.0f, 250.0f + dy}; t.walls[5].pts[1] = {220.0f, 270.0f + dy};
    t.walls[5].pts[2] = {220.0f, 301.5f + dy}; t.walls[5].pts[3] = {169.0f, 329.2f + dy};
    t.wallCount = 6;

    t.oneWayGate = { {234.0f, 24.0f}, {234.0f, 54.0f}, 0.0f };
    t.rolloverCount = 3;
    t.rollovers[0] = { {93.5f, 66.0f}, 8.0f, 7.0f, {93.5f, 44.0f} };
    t.rollovers[1] = { {119.0f, 66.0f}, 8.0f, 7.0f, {119.0f, 44.0f} };
    t.rollovers[2] = { {144.5f, 66.0f}, 8.0f, 7.0f, {144.5f, 44.0f} };

    t.leftFlipper = { {70.0f, 336.0f + dy}, 42.5f, 0.44f, -0.58f, false };
    t.rightFlipper = { {168.0f, 336.0f + dy}, 42.5f, -0.44f, 0.58f, true };

    t.slingshotCount = 2;
    t.slingshots[0] = {
        { {52.0f, 258.0f + dy}, {52.0f, 291.0f + dy}, {73.0f, 297.0f + dy} },
        {52.0f, 258.0f + dy}, {73.0f, 297.0f + dy}, {0.56f, -0.8285f}, false
    };
    t.slingshots[1] = {
        { {186.0f, 258.0f + dy}, {186.0f, 291.0f + dy}, {165.0f, 297.0f + dy} },
        {186.0f, 258.0f + dy}, {165.0f, 297.0f + dy}, {-0.56f, -0.8285f}, true
    };

    t.postCount = 2;
    t.posts[0] = { {29.0f, 258.0f + dy}, 3.0f, true };
    t.posts[1] = { {220.0f, 270.0f + dy}, 3.0f, true };
    return t;
}

void addTopLeftPocket(TableDef& t, HoleKind kind, bool startsLocked) {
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
    if (t.upperFlipperCount < 2) {
        t.upperFlippers[t.upperFlipperCount++] = { {pivotX, pivotY}, lengthPx,
                                                   isRight ? -0.42f : 0.42f,
                                                   isRight ? 0.56f : -0.56f, isRight };
    }
}

TableDef buildArcadeCryptTable() {
    TableDef t = detail::makeBaseCabinetCore(BiomeId::ArcadeCrypt, "ARCADE CRYPT", 380);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;
    t.rolloverReward = RolloverRewardKind::DefensePostKick;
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
    detail::setCryptRightRamp(t.ramps[0], t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {52.0f, 152.0f};  t.sockets[1] = {186.0f, 152.0f};
    t.sockets[2] = {66.0f, 212.0f};  t.sockets[3] = {119.0f, 214.0f};
    t.sockets[4] = {172.0f, 212.0f}; t.sockets[5] = {119.0f, 266.0f};
    detail::setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 126.0f});
    return t;
}

TableDef buildClockworkFoundryTable() {
    // 444px Asymmetric Two-Tier Workshop: diagonal baffle chute -> right upper flipper + diagonal piston
    TableDef t = detail::makeBaseCabinetCore(BiomeId::ClockworkFoundry, "CLOCKWORK FOUNDRY", 444);
    t.bossArenaStyle = BossArenaStyle::GearArena;
    t.rolloverReward = RolloverRewardKind::EmpowerSurge;
    detail::addTopLeftPocket(t, HoleKind::Shop, true);
    detail::addSidePocket(t, true, 160.0f, HoleKind::Multiball, true);

    // Left drop bank wall
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 206.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 214.0f};
    t.walls[t.wallCount].pts[2] = {24.0f, 268.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 278.0f};
    ++t.wallCount;

    // 28-deg mid-left workshop divider rail feeding balls across toward the right upper flipper
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {52.0f, 232.0f}; t.walls[t.wallCount].pts[1] = {112.0f, 264.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;
    t.posts[t.postCount++] = { {52.0f, 232.0f}, 3.0f, true };
    t.posts[t.postCount++] = { {112.0f, 264.0f}, 3.0f, true };

    detail::addUpperFlipperWithGuide(t, true, 276.0f, 34.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {21.0f, 220.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };
    t.dropTargets[1] = { {23.5f, 240.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };
    t.dropTargets[2] = { {26.0f, 260.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {86.0f, 112.0f}, 13.0f, true };
    t.bumpers[1] = { {146.0f, 112.0f}, 13.0f, true };

    t.gearCount = 2;
    t.gears[0] = { {66.0f, 174.0f}, 13.0f, 3.6f, 2.8f, 2.2f };
    t.gears[1] = { {162.0f, 158.0f}, 13.0f, -3.6f, 2.8f, 2.2f };

    // Steep diagonal foundry piston sweeping across the upper-mid gear shaft
    t.movingObstacleCount = 1;
    t.movingObstacles[0] = { {112.0f, 176.0f}, {158.0f, 234.0f}, 11.0f, 2.1f, 0.0f, 3.2f, true };

    t.spinner = { {218.0f, 110.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    detail::setLeftOrbitRamp(t.ramps[0], 24.0f, 194.0f, -3.0f, t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {119.0f, 92.0f};  t.sockets[1] = {119.0f, 140.0f};
    t.sockets[2] = {66.0f, 286.0f};  t.sockets[3] = {119.0f, 304.0f};
    t.sockets[4] = {166.0f, 304.0f}; t.sockets[5] = {119.0f, 354.0f};
    detail::setStandardLeds(t, {24.0f, 206.0f}, {218.0f, 130.0f});
    return t;
}

TableDef buildNeonCasinoTable() {
    // 348px Roulette Pin-Deck: 5-bumper semicircular roulette arc + twin angled wing rails
    TableDef t = detail::makeBaseCabinetCore(BiomeId::NeonCasino, "NEON CASINO", 348);
    t.bossArenaStyle = BossArenaStyle::OuterBumpers;
    t.rolloverReward = RolloverRewardKind::CoinJackpot;
    detail::addSidePocket(t, false, 186.0f, HoleKind::Shop, true);
    detail::addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 138.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 146.0f};
    t.walls[t.wallCount].pts[2] = {216.0f, 198.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 208.0f};
    ++t.wallCount;

    // Twin 31-deg casino wing rails funneling into a fast center chute above the slingshots
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {64.0f, 196.0f}; t.walls[t.wallCount].pts[1] = {94.0f, 214.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {174.0f, 196.0f}; t.walls[t.wallCount].pts[1] = {144.0f, 214.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;
    t.posts[t.postCount++] = { {64.0f, 196.0f}, 3.0f, true };
    t.posts[t.postCount++] = { {174.0f, 196.0f}, 3.0f, true };

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {214.0f, 152.0f}, 3.5f, 7.5f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[1] = { {212.0f, 171.0f}, 3.5f, 7.5f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[2] = { {210.0f, 190.0f}, 3.5f, 7.5f, 0.10f, {-0.995f, -0.10f} };

    // 5-bumper semicircular roulette crown + center spindle
    t.bumperCount = 5;
    t.bumpers[0] = { {62.0f, 146.0f}, 12.0f, false };
    t.bumpers[1] = { {92.0f, 110.0f}, 12.0f, true };
    t.bumpers[2] = { {146.0f, 110.0f}, 12.0f, true };
    t.bumpers[3] = { {176.0f, 146.0f}, 12.0f, false };
    t.bumpers[4] = { {119.0f, 166.0f}, 12.0f, true };

    t.spinner = { {18.0f, 132.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    detail::setCryptRightRamp(t.ramps[0], t.boardH);
    t.ramps[0].entryCenterPx = {218.0f, 122.0f};
    t.ramps[0].pts[0] = {218.0f, 120.0f};
    detail::setLeftOrbitRamp(t.ramps[1], 20.0f, 120.0f, -3.6f, t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {88.0f, 178.0f};  t.sockets[1] = {150.0f, 178.0f};
    t.sockets[2] = {119.0f, 206.0f}; t.sockets[3] = {88.0f, 234.0f};
    t.sockets[4] = {150.0f, 234.0f}; t.sockets[5] = {119.0f, 258.0f};
    detail::setStandardLeds(t, {218.0f, 136.0f}, {18.0f, 148.0f});
    return t;
}

TableDef buildVoidObservatoryTable() {
    // 380px Twin-Orbit Split Chamber: central diamond prism island + 2 opposing diagonal asteroids
    TableDef t = detail::makeBaseCabinetCore(BiomeId::VoidObservatory, "VOID OBSERVATORY", 380);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;
    t.baseGravityScale = 0.84f;
    t.rolloverReward = RolloverRewardKind::MultiballFastLock;
    detail::addTopLeftPocket(t, HoleKind::Shop, true);
    detail::addSidePocket(t, true, 172.0f, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 158.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 166.0f};
    t.walls[t.wallCount].pts[2] = {24.0f, 224.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 236.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {232.0f, 206.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 222.0f};
    t.walls[t.wallCount].pts[2] = {232.0f, 236.0f};
    ++t.wallCount;

    // Central 39-deg diamond prism island splitting left & right orbital lanes
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {94.0f, 146.0f};
    t.walls[t.wallCount].pts[1] = {119.0f, 126.0f};
    t.walls[t.wallCount].pts[2] = {144.0f, 146.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {94.0f, 146.0f};
    t.walls[t.wallCount].pts[1] = {119.0f, 166.0f};
    t.walls[t.wallCount].pts[2] = {144.0f, 146.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.5f, 174.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[1] = { {23.0f, 194.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };
    t.dropTargets[2] = { {25.5f, 214.0f}, 3.5f, 8.0f, -0.124f, {0.992f, -0.124f} };

    // 3 asymmetric orbital moon bumpers
    t.bumperCount = 3;
    t.bumpers[0] = { {60.0f, 144.0f}, 12.0f, false };
    t.bumpers[1] = { {174.0f, 112.0f}, 12.0f, true };
    t.bumpers[2] = { {119.0f, 206.0f}, 12.0f, false };

    // 2 counter-phased diagonal orbiting asteroids on opposite flanks
    t.movingObstacleCount = 2;
    t.movingObstacles[0] = { {70.0f, 198.0f}, {82.0f, 238.0f}, 10.5f, 1.9f, 0.0f, 3.0f, false };
    t.movingObstacles[1] = { {168.0f, 198.0f}, {156.0f, 238.0f}, 10.5f, 1.9f, 3.14f, 3.0f, true };

    t.hasWarpPair = true;
    t.warpA = {202.0f, 226.0f};
    t.warpB = {119.0f, 102.0f};
    t.warpRadiusPx = 11.5f;

    t.spinner = { {18.0f, 146.0f}, 10.0f, 5.0f };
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
    t.sockets[0] = {64.0f, 114.0f};  t.sockets[1] = {174.0f, 148.0f};
    t.sockets[2] = {48.0f, 218.0f};  t.sockets[3] = {190.0f, 218.0f};
    t.sockets[4] = {119.0f, 254.0f}; t.sockets[5] = {119.0f, 286.0f};
    detail::setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 134.0f});
    return t;
}

} // namespace detail
} // namespace data
