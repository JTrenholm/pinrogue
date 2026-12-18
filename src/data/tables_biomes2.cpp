#include "data/tables_data.h"

#include <algorithm>
#include <cmath>

namespace data {
namespace detail {

TableDef buildCosmicCoreTable() {
    TableDef t = makeBaseCabinetCore(BiomeId::CosmicCore, "COSMIC CORE");
    addSidePocket(t, false, 162.0f, HoleKind::Shop, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 142.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 150.0f};
    t.walls[t.wallCount].pts[2] = {216.0f, 200.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 212.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {6.0f, 192.0f}; t.walls[t.wallCount].pts[1] = {18.0f, 212.0f};
    ++t.wallCount;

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

    t.spinner = { {18.0f, 108.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    setCryptRightRamp(t.ramps[0]);
    t.ramps[0].entryCenterPx = {218.0f, 126.0f};
    t.ramps[0].pts[0] = {218.0f, 124.0f};
    setLeftOrbitRamp(t.ramps[1], 20.0f, 126.0f, -3.6f);

    t.socketCount = 6;
    t.sockets[0] = {72.0f, 164.0f};  t.sockets[1] = {180.0f, 164.0f};
    t.sockets[2] = {76.0f, 224.0f};  t.sockets[3] = {119.0f, 218.0f};
    t.sockets[4] = {162.0f, 224.0f}; t.sockets[5] = {119.0f, 266.0f};
    setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 90.0f});
    return t;
}

TableDef buildSunkenReactorTable() {
    TableDef t = makeBaseCabinetCore(BiomeId::SunkenReactor, "SUNKEN REACTOR");
    addTopLeftPocket(t, HoleKind::Shop, true);
    addSidePocket(t, true, 184.0f, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 136.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 144.0f};
    t.walls[t.wallCount].pts[2] = {20.0f, 192.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 200.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {6.0f, 198.0f};  t.walls[t.wallCount].pts[1] = {18.0f, 210.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.0f, 150.0f}, 3.5f, 8.0f, -0.08f, {0.997f, -0.08f} };
    t.dropTargets[1] = { {21.5f, 168.0f}, 3.5f, 8.0f, -0.08f, {0.997f, -0.08f} };
    t.dropTargets[2] = { {23.0f, 186.0f}, 3.5f, 8.0f, -0.08f, {0.997f, -0.08f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {76.0f, 114.0f}, 13.0f, false };
    t.bumpers[1] = { {162.0f, 114.0f}, 13.0f, true };

    t.gearCount = 1;
    t.gears[0] = { {119.0f, 164.0f}, 13.0f, 3.8f, 2.4f, 2.2f };

    t.hasUpperFlipper = true;
    t.upperFlipper = { {22.0f, 214.0f}, 30.0f, 0.42f, -0.56f, false };

    t.spinner = { {18.0f, 108.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setCryptRightRamp(t.ramps[0]);

    t.socketCount = 6;
    t.sockets[0] = {60.0f, 158.0f};  t.sockets[1] = {174.0f, 152.0f};
    t.sockets[2] = {68.0f, 224.0f};  t.sockets[3] = {119.0f, 216.0f};
    t.sockets[4] = {168.0f, 224.0f}; t.sockets[5] = {119.0f, 266.0f};
    setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 126.0f});
    return t;
}

TableDef buildObsidianVaultTable() {
    TableDef t = makeBaseCabinetCore(BiomeId::ObsidianVault, "OBSIDIAN VAULT");
    // Top-Center Vault Hole guarded by 3 horizontal Drop Targets
    t.walls[t.wallCount].count = 5;
    t.walls[t.wallCount].pts[0] = {98.0f, 114.0f}; t.walls[t.wallCount].pts[1] = {98.0f, 88.0f};
    t.walls[t.wallCount].pts[2] = {119.0f, 82.0f}; t.walls[t.wallCount].pts[3] = {140.0f, 88.0f};
    t.walls[t.wallCount].pts[4] = {140.0f, 114.0f};
    ++t.wallCount;
    t.posts[t.postCount++] = { {98.0f, 114.0f}, 2.0f, true };
    t.posts[t.postCount++] = { {140.0f, 114.0f}, 2.0f, true };
    t.holes[t.holeCount++] = { {119.0f, 98.0f}, 8.5f, HoleKind::Shop, 2.6f, 12.5f,
                               {102.0f, 114.0f}, {136.0f, 114.0f}, true };
    addSidePocket(t, true, 198.0f, HoleKind::Multiball, true);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {101.0f, 124.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };
    t.dropTargets[1] = { {119.0f, 124.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };
    t.dropTargets[2] = { {137.0f, 124.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {64.0f, 152.0f}, 13.0f, true };
    t.bumpers[1] = { {174.0f, 152.0f}, 13.0f, true };

    t.spinner = { {218.0f, 112.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setLeftOrbitRamp(t.ramps[0], 24.0f, 134.0f, -4.2f);

    t.socketCount = 6;
    t.sockets[0] = {54.0f, 102.0f};  t.sockets[1] = {184.0f, 102.0f};
    t.sockets[2] = {74.0f, 208.0f};  t.sockets[3] = {119.0f, 194.0f};
    t.sockets[4] = {164.0f, 214.0f}; t.sockets[5] = {119.0f, 264.0f};
    setStandardLeds(t, {24.0f, 150.0f}, {218.0f, 132.0f});
    return t;
}

TableDef buildPlagueWarrenTable() {
    TableDef t = makeBaseCabinetCore(BiomeId::PlagueWarren, "PLAGUE WARREN");
    t.baseGravityScale = 1.06f;
    addSidePocket(t, false, 190.0f, HoleKind::Battle, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 164.0f}; t.walls[t.wallCount].pts[1] = {206.0f, 192.0f};
    t.walls[t.wallCount].pts[2] = {216.0f, 224.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 236.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {214.0f, 174.0f}, 3.5f, 8.0f, 0.72f, {-0.75f, -0.66f} };
    t.dropTargets[1] = { {206.0f, 196.0f}, 3.5f, 8.0f, -0.30f, {-0.95f, 0.30f} };
    t.dropTargets[2] = { {214.0f, 216.0f}, 3.5f, 8.0f, -0.30f, {-0.95f, 0.30f} };

    t.bumperCount = 4;
    t.bumpers[0] = { {78.0f, 108.0f}, 13.0f, false };
    t.bumpers[1] = { {134.0f, 102.0f}, 13.0f, true };
    t.bumpers[2] = { {172.0f, 140.0f}, 13.0f, false };
    t.bumpers[3] = { {108.0f, 156.0f}, 13.0f, true };

    t.spinner = { {18.0f, 126.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setCryptRightRamp(t.ramps[0]);

    t.socketCount = 6;
    t.sockets[0] = {52.0f, 148.0f};  t.sockets[1] = {184.0f, 106.0f};
    t.sockets[2] = {74.0f, 212.0f};  t.sockets[3] = {119.0f, 216.0f};
    t.sockets[4] = {164.0f, 218.0f}; t.sockets[5] = {119.0f, 268.0f};
    setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 144.0f});
    return t;
}

TableDef buildFrostSpireTable() {
    TableDef t = makeBaseCabinetCore(BiomeId::FrostSpire, "FROST SPIRE");
    t.baseGravityScale = 0.90f;
    addTopLeftPocket(t, HoleKind::Shop, true);
    addSidePocket(t, true, 216.0f, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {52.0f, 102.0f};  t.walls[t.wallCount].pts[1] = {72.0f, 118.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {186.0f, 102.0f}; t.walls[t.wallCount].pts[1] = {166.0f, 118.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 194.0f};   t.walls[t.wallCount].pts[1] = {16.0f, 202.0f};
    t.walls[t.wallCount].pts[2] = {24.0f, 246.0f};  t.walls[t.wallCount].pts[3] = {6.0f, 254.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.0f, 208.0f}, 3.5f, 7.5f, -0.14f, {0.99f, -0.14f} };
    t.dropTargets[1] = { {22.5f, 224.0f}, 3.5f, 7.5f, -0.14f, {0.99f, -0.14f} };
    t.dropTargets[2] = { {25.0f, 240.0f}, 3.5f, 7.5f, -0.14f, {0.99f, -0.14f} };

    t.bumperCount = 3;
    t.bumpers[0] = { {119.0f, 108.0f}, 13.0f, false };
    t.bumpers[1] = { {84.0f, 164.0f}, 13.0f, true };
    t.bumpers[2] = { {154.0f, 164.0f}, 13.0f, true };

    t.hasWarpPair = true;
    t.warpA = {34.0f, 172.0f};
    t.warpB = {204.0f, 172.0f};
    t.warpRadiusPx = 12.0f;

    t.spinner = { {18.0f, 134.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    WireformRampDef& r = t.ramps[0];
    r.enabled = true; r.entryCenterPx = {218.0f, 122.0f};
    r.entryHalfW = 10.0f; r.entryHalfH = 6.0f;
    r.minEntryVyMps = -3.5f; r.exitVxMps = 0.25f; r.exitVyMps = 6.2f;
    r.ptCount = 10;
    r.pts[0] = {218.0f, 120.0f}; r.pts[1] = {214.0f, 74.0f};
    r.pts[2] = {174.0f, 40.0f};  r.pts[3] = {104.0f, 38.0f};
    r.pts[4] = {46.0f, 64.0f};   r.pts[5] = {58.0f, 132.0f};
    r.pts[6] = {120.0f, 186.0f}; r.pts[7] = {92.0f, 226.0f};
    r.pts[8] = {48.0f, 250.0f};  r.pts[9] = {40.5f, 276.0f};

    t.socketCount = 6;
    t.sockets[0] = {60.0f, 138.0f};  t.sockets[1] = {178.0f, 138.0f};
    t.sockets[2] = {74.0f, 214.0f};  t.sockets[3] = {119.0f, 212.0f};
    t.sockets[4] = {164.0f, 214.0f}; t.sockets[5] = {119.0f, 268.0f};
    setStandardLeds(t, {218.0f, 142.0f}, {18.0f, 150.0f});
    return t;
}

TableDef buildEmberFurnaceTable() {
    TableDef t = makeBaseCabinetCore(BiomeId::EmberFurnace, "EMBER FURNACE");
    addSidePocket(t, false, 186.0f, HoleKind::Shop, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 142.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 150.0f};
    t.walls[t.wallCount].pts[2] = {216.0f, 198.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 210.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {232.0f, 206.0f}; t.walls[t.wallCount].pts[1] = {220.0f, 218.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {214.0f, 154.0f}, 3.5f, 7.5f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[1] = { {212.0f, 172.0f}, 3.5f, 7.5f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[2] = { {210.0f, 190.0f}, 3.5f, 7.5f, 0.10f, {-0.995f, -0.10f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {94.0f, 110.0f}, 13.0f, true };
    t.bumpers[1] = { {144.0f, 110.0f}, 13.0f, true };

    t.gearCount = 2;
    t.gears[0] = { {74.0f, 166.0f}, 13.0f, 3.8f, 2.6f, 2.2f };
    t.gears[1] = { {164.0f, 166.0f}, 13.0f, -3.8f, 2.6f, 2.2f };

    t.hasUpperFlipper = true;
    t.upperFlipper = { {216.0f, 222.0f}, 30.0f, -0.42f, 0.56f, true };

    t.spinner = { {18.0f, 150.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    setCryptRightRamp(t.ramps[0]);
    t.ramps[0].entryCenterPx = {218.0f, 126.0f};
    t.ramps[0].pts[0] = {218.0f, 124.0f};
    setLeftOrbitRamp(t.ramps[1], 20.0f, 126.0f, -3.6f);

    t.socketCount = 6;
    t.sockets[0] = {54.0f, 134.0f};  t.sockets[1] = {184.0f, 134.0f};
    t.sockets[2] = {74.0f, 220.0f};  t.sockets[3] = {119.0f, 206.0f};
    t.sockets[4] = {164.0f, 220.0f}; t.sockets[5] = {119.0f, 266.0f};
    setStandardLeds(t, {218.0f, 142.0f}, {18.0f, 134.0f});
    return t;
}

} // namespace detail
} // namespace data
