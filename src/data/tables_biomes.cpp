#include "data/tables_data.h"

#include <algorithm>

namespace data {
namespace {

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

void setStandardLeds(TableDef& t, Vec2 rampLed, Vec2 spinnerLed) {
    t.ledCount = 12;
    t.leds[0] = {119.0f, 298.0f}; t.ledRoles[0] = LedRole::ComboLadder;     t.ledArgs[0] = 2;
    t.leds[1] = {119.0f, 286.0f}; t.ledRoles[1] = LedRole::ComboLadder;     t.ledArgs[1] = 4;
    t.leds[2] = {119.0f, 242.0f}; t.ledRoles[2] = LedRole::ComboLadder;     t.ledArgs[2] = 6;
    t.leds[3] = {119.0f, 192.0f}; t.ledRoles[3] = LedRole::ComboLadder;     t.ledArgs[3] = 8;
    t.leds[4] = {44.0f, 108.0f};  t.ledRoles[4] = LedRole::ShopAlcove;      t.ledArgs[4] = 0;
    t.leds[5] = {194.0f, 108.0f}; t.ledRoles[5] = LedRole::MultiballAlcove; t.ledArgs[5] = 1;
    t.leds[6] = rampLed;          t.ledRoles[6] = LedRole::RampEntry;       t.ledArgs[6] = 0;
    t.leds[7] = spinnerLed;       t.ledRoles[7] = LedRole::SpinnerLane;     t.ledArgs[7] = 0;
    t.leds[8] = {119.0f, 344.0f}; t.ledRoles[8] = LedRole::BallSaveShield;  t.ledArgs[8] = 0;
    t.leds[9] = {t.dropTargets[0].centerPx.x + t.dropTargets[0].normal.x * 15.0f, t.dropTargets[0].centerPx.y};
    t.ledRoles[9] = LedRole::DropProgress; t.ledArgs[9] = 0;
    t.leds[10] = {t.dropTargets[1].centerPx.x + t.dropTargets[1].normal.x * 15.0f, t.dropTargets[1].centerPx.y};
    t.ledRoles[10] = LedRole::DropProgress; t.ledArgs[10] = 1;
    t.leds[11] = {t.dropTargets[2].centerPx.x + t.dropTargets[2].normal.x * 15.0f, t.dropTargets[2].centerPx.y};
    t.ledRoles[11] = LedRole::DropProgress; t.ledArgs[11] = 2;
}

TableDef makeBaseCabinet(BiomeId id, const char* name) {
    TableDef t{};
    t.biomeId = id;
    t.tableName = name;
    t.dome = { {6.0f, 56.0f}, {6.0f, -12.0f}, {254.0f, -12.0f}, {254.0f, 56.0f}, kDomeSegments };

    t.walls[0].count = 4;
    t.walls[0].pts[0] = {30.0f, 128.0f}; t.walls[0].pts[1] = {30.0f, 62.0f};
    t.walls[0].pts[2] = {58.0f, 62.0f};  t.walls[0].pts[3] = {58.0f, 92.0f};
    t.walls[1].count = 4;
    t.walls[1].pts[0] = {208.0f, 124.0f}; t.walls[1].pts[1] = {208.0f, 62.0f};
    t.walls[1].pts[2] = {180.0f, 62.0f};  t.walls[1].pts[3] = {180.0f, 92.0f};
    t.walls[2].count = 2; t.walls[2].pts[0] = {81.0f, 56.0f};  t.walls[2].pts[1] = {81.0f, 78.0f};
    t.walls[3].count = 2; t.walls[3].pts[0] = {106.0f, 54.0f}; t.walls[3].pts[1] = {106.0f, 78.0f};
    t.walls[4].count = 2; t.walls[4].pts[0] = {132.0f, 54.0f}; t.walls[4].pts[1] = {132.0f, 78.0f};
    t.walls[5].count = 2; t.walls[5].pts[0] = {157.0f, 56.0f}; t.walls[5].pts[1] = {157.0f, 78.0f};
    t.walls[6].count = 3;
    t.walls[6].pts[0] = {29.0f, 258.0f}; t.walls[6].pts[1] = {29.0f, 307.5f}; t.walls[6].pts[2] = {69.0f, 329.2f};
    t.walls[7].count = 4;
    t.walls[7].pts[0] = {232.0f, 250.0f}; t.walls[7].pts[1] = {220.0f, 270.0f};
    t.walls[7].pts[2] = {220.0f, 301.5f}; t.walls[7].pts[3] = {169.0f, 329.2f};
    t.wallCount = 8;

    t.oneWayGate = { {234.0f, 24.0f}, {234.0f, 54.0f}, 0.0f };

    t.rolloverCount = 3;
    t.rollovers[0] = { {93.5f, 66.0f}, 8.0f, 7.0f, {93.5f, 44.0f} };
    t.rollovers[1] = { {119.0f, 66.0f}, 8.0f, 7.0f, {119.0f, 44.0f} };
    t.rollovers[2] = { {144.5f, 66.0f}, 8.0f, 7.0f, {144.5f, 44.0f} };

    t.holeCount = 2;
    t.holes[0] = { {44.0f, 77.0f}, 8.5f, HoleKind::Shop, 2.8f, 13.7f, {30.0f, 96.0f}, {58.0f, 92.0f}, true };
    t.holes[1] = { {194.0f, 77.0f}, 8.5f, HoleKind::Multiball, -2.8f, 13.7f, {180.0f, 92.0f}, {208.0f, 96.0f}, true };

    t.leftFlipper = { {70.0f, 336.0f}, 40.0f, 0.44f, -0.58f, false };
    t.rightFlipper = { {168.0f, 336.0f}, 40.0f, -0.44f, 0.58f, true };

    t.slingshotCount = 2;
    t.slingshots[0] = {
        { {52.0f, 258.0f}, {52.0f, 291.0f}, {73.0f, 297.0f} },
        {52.0f, 258.0f}, {73.0f, 297.0f}, {0.56f, -0.8285f}, false
    };
    t.slingshots[1] = {
        { {186.0f, 258.0f}, {186.0f, 291.0f}, {165.0f, 297.0f} },
        {186.0f, 258.0f}, {165.0f, 297.0f}, {-0.56f, -0.8285f}, true
    };

    t.postCount = 6;
    t.posts[0] = { {29.0f, 258.0f}, 3.0f, true };  t.posts[1] = { {220.0f, 270.0f}, 3.0f, true };
    t.posts[2] = { {30.0f, 128.0f}, 2.0f, false }; t.posts[3] = { {208.0f, 124.0f}, 2.0f, false };
    t.posts[4] = { {58.0f, 92.0f}, 2.0f, true };   t.posts[5] = { {180.0f, 92.0f}, 2.0f, true };
    return t;
}

TableDef buildArcadeCryptTable() {
    TableDef t = makeBaseCabinet(BiomeId::ArcadeCrypt, "ARCADE CRYPT");
    t.walls[8].count = 4;
    t.walls[8].pts[0] = {6.0f, 148.0f}; t.walls[8].pts[1] = {16.0f, 156.0f};
    t.walls[8].pts[2] = {24.0f, 220.0f}; t.walls[8].pts[3] = {6.0f, 232.0f};
    t.walls[9].count = 4;
    t.walls[9].pts[0] = {232.0f, 162.0f}; t.walls[9].pts[1] = {223.0f, 176.0f};
    t.walls[9].pts[2] = {226.0f, 212.0f}; t.walls[9].pts[3] = {232.0f, 224.0f};
    t.wallCount = 10;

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
    setCryptRightRamp(t.ramps[0]);

    t.socketCount = 6;
    t.sockets[0] = {52.0f, 152.0f};  t.sockets[1] = {186.0f, 152.0f};
    t.sockets[2] = {66.0f, 212.0f};  t.sockets[3] = {119.0f, 214.0f};
    t.sockets[4] = {172.0f, 212.0f}; t.sockets[5] = {119.0f, 266.0f};
    setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 126.0f});
    return t;
}

TableDef buildClockworkFoundryTable() {
    TableDef t = makeBaseCabinet(BiomeId::ClockworkFoundry, "CLOCKWORK FOUNDRY");
    t.walls[8].count = 4;
    t.walls[8].pts[0] = {6.0f, 174.0f}; t.walls[8].pts[1] = {16.0f, 182.0f};
    t.walls[8].pts[2] = {24.0f, 236.0f}; t.walls[8].pts[3] = {6.0f, 246.0f};
    t.walls[9].count = 2;
    t.walls[9].pts[0] = {232.0f, 198.0f}; t.walls[9].pts[1] = {222.0f, 218.0f};
    t.wallCount = 10;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {21.0f, 188.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };
    t.dropTargets[1] = { {23.5f, 208.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };
    t.dropTargets[2] = { {26.0f, 228.0f}, 3.5f, 8.0f, -0.13f, {0.991f, -0.13f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {94.0f, 114.0f}, 13.0f, true };
    t.bumpers[1] = { {144.0f, 114.0f}, 13.0f, true };

    t.gearCount = 2;
    t.gears[0] = { {66.0f, 168.0f}, 13.0f, 3.6f, 2.8f, 2.2f };
    t.gears[1] = { {172.0f, 168.0f}, 13.0f, -3.6f, 2.8f, 2.2f };

    t.hasUpperFlipper = true;
    t.upperFlipper = { {218.0f, 224.0f}, 30.0f, -0.42f, 0.56f, true };

    t.spinner = { {218.0f, 110.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setLeftOrbitRamp(t.ramps[0], 24.0f, 152.0f, -3.4f);

    t.socketCount = 6;
    t.sockets[0] = {119.0f, 92.0f};  t.sockets[1] = {119.0f, 142.0f};
    t.sockets[2] = {119.0f, 198.0f}; t.sockets[3] = {66.0f, 228.0f};
    t.sockets[4] = {158.0f, 228.0f}; t.sockets[5] = {119.0f, 258.0f};
    setStandardLeds(t, {24.0f, 166.0f}, {218.0f, 130.0f});
    return t;
}

TableDef buildNeonCasinoTable() {
    TableDef t = makeBaseCabinet(BiomeId::NeonCasino, "NEON CASINO");
    t.walls[8].count = 4;
    t.walls[8].pts[0] = {232.0f, 162.0f}; t.walls[8].pts[1] = {222.0f, 170.0f};
    t.walls[8].pts[2] = {216.0f, 224.0f}; t.walls[8].pts[3] = {232.0f, 236.0f};
    t.walls[9].count = 3;
    t.walls[9].pts[0] = {6.0f, 224.0f}; t.walls[9].pts[1] = {16.0f, 238.0f};
    t.walls[9].pts[2] = {6.0f, 250.0f};
    t.wallCount = 10;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {214.0f, 176.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[1] = { {212.0f, 196.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[2] = { {210.0f, 216.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };

    t.bumperCount = 4;
    t.bumpers[0] = { {119.0f, 104.0f}, 13.0f, true };
    t.bumpers[1] = { {82.0f, 140.0f}, 13.0f, false };
    t.bumpers[2] = { {156.0f, 140.0f}, 13.0f, false };
    t.bumpers[3] = { {119.0f, 176.0f}, 13.0f, true };

    t.spinner = { {18.0f, 156.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    setCryptRightRamp(t.ramps[0]);
    t.ramps[0].entryCenterPx = {218.0f, 126.0f};
    t.ramps[0].pts[0] = {218.0f, 124.0f};
    setLeftOrbitRamp(t.ramps[1], 20.0f, 126.0f, -3.6f);

    t.socketCount = 6;
    t.sockets[0] = {50.0f, 178.0f};  t.sockets[1] = {188.0f, 178.0f};
    t.sockets[2] = {72.0f, 218.0f};  t.sockets[3] = {119.0f, 218.0f};
    t.sockets[4] = {166.0f, 218.0f}; t.sockets[5] = {119.0f, 266.0f};
    setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 176.0f});
    return t;
}

TableDef buildVoidObservatoryTable() {
    TableDef t = makeBaseCabinet(BiomeId::VoidObservatory, "VOID OBSERVATORY");
    t.baseGravityScale = 0.84f;
    t.walls[8].count = 4;
    t.walls[8].pts[0] = {6.0f, 158.0f}; t.walls[8].pts[1] = {16.0f, 166.0f};
    t.walls[8].pts[2] = {24.0f, 224.0f}; t.walls[8].pts[3] = {6.0f, 236.0f};
    t.walls[9].count = 3;
    t.walls[9].pts[0] = {232.0f, 158.0f}; t.walls[9].pts[1] = {222.0f, 176.0f};
    t.walls[9].pts[2] = {232.0f, 198.0f};
    t.wallCount = 10;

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
    t.warpB = {42.0f, 112.0f};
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
    t.sockets[0] = {52.0f, 154.0f};  t.sockets[1] = {186.0f, 154.0f};
    t.sockets[2] = {74.0f, 224.0f};  t.sockets[3] = {119.0f, 232.0f};
    t.sockets[4] = {162.0f, 224.0f}; t.sockets[5] = {119.0f, 272.0f};
    setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 134.0f});
    return t;
}

TableDef buildCosmicCoreTable() {
    TableDef t = makeBaseCabinet(BiomeId::CosmicCore, "COSMIC CORE");
    t.walls[8].count = 4;
    t.walls[8].pts[0] = {232.0f, 142.0f}; t.walls[8].pts[1] = {222.0f, 150.0f};
    t.walls[8].pts[2] = {216.0f, 200.0f}; t.walls[8].pts[3] = {232.0f, 212.0f};
    t.walls[9].count = 2;
    t.walls[9].pts[0] = {6.0f, 192.0f}; t.walls[9].pts[1] = {18.0f, 212.0f};
    t.wallCount = 10;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {214.0f, 152.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[1] = { {212.0f, 172.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[2] = { {210.0f, 192.0f}, 3.5f, 8.0f, 0.10f, {-0.995f, -0.10f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {76.0f, 122.0f}, 13.0f, false };
    t.bumpers[1] = { {162.0f, 122.0f}, 13.0f, true };

    t.gearCount = 1;
    t.gears[0] = { {119.0f, 164.0f}, 13.0f, 4.2f, 2.8f, 2.2f };

    t.hasUpperFlipper = true;
    t.upperFlipper = { {22.0f, 218.0f}, 30.0f, 0.42f, -0.56f, false };

    t.hasWarpPair = true;
    t.warpA = {202.0f, 224.0f};
    t.warpB = {119.0f, 94.0f};
    t.warpRadiusPx = 11.5f;

    t.spinner = { {18.0f, 156.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    setCryptRightRamp(t.ramps[0]);
    t.ramps[0].entryCenterPx = {218.0f, 126.0f};
    t.ramps[0].pts[0] = {218.0f, 124.0f};
    setLeftOrbitRamp(t.ramps[1], 20.0f, 126.0f, -3.6f);

    t.socketCount = 6;
    t.sockets[0] = {58.0f, 164.0f};  t.sockets[1] = {180.0f, 164.0f};
    t.sockets[2] = {76.0f, 224.0f};  t.sockets[3] = {119.0f, 218.0f};
    t.sockets[4] = {162.0f, 224.0f}; t.sockets[5] = {119.0f, 266.0f};
    setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 176.0f});
    return t;
}

} // namespace

const char* biomeName(BiomeId id) {
    static constexpr const char* kNames[kBiomeCount] = {
        "ARCADE CRYPT", "CLOCKWORK FOUNDRY", "NEON CASINO", "VOID OBSERVATORY", "COSMIC CORE"
    };
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBiomeCount) ? kNames[idx] : kNames[0];
}

const char* biomeShortName(BiomeId id) {
    static constexpr const char* kShort[kBiomeCount] = { "CRYPT", "FOUNDRY", "CASINO", "VOID", "COSMIC" };
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBiomeCount) ? kShort[idx] : kShort[0];
}

BiomeId biomeForFloor(int floorNum) {
    return static_cast<BiomeId>(((std::max(1, floorNum) - 1) / 4) % kBiomeCount);
}

const TableDef& getTableForBiome(BiomeId id) {
    static const TableDef kTables[kBiomeCount] = {
        buildArcadeCryptTable(), buildClockworkFoundryTable(),
        buildNeonCasinoTable(), buildVoidObservatoryTable(), buildCosmicCoreTable()
    };
    const int idx = static_cast<int>(id);
    return (idx >= 0 && idx < kBiomeCount) ? kTables[idx] : kTables[0];
}

const TableDef& getArcadeCryptTable() { return getTableForBiome(BiomeId::ArcadeCrypt); }

} // namespace data