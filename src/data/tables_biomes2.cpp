#include "data/tables_data.h"

#include <algorithm>
#include <cmath>

namespace data {
namespace detail {

TableDef buildCosmicCoreTable() {
    // 444px Grand Cathedral Funnel: hourglass wing cheeks + dual upper flippers + 4-post star diamond
    TableDef t = makeBaseCabinetCore(BiomeId::CosmicCore, "COSMIC CORE", 444);
    t.bossArenaStyle = BossArenaStyle::GrandArena;
    t.rolloverReward = RolloverRewardKind::EmpowerSurge;
    addSidePocket(t, false, 158.0f, HoleKind::Shop, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    // Bold right cathedral wing cheek housing the 3 drop targets
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 144.0f}; t.walls[t.wallCount].pts[1] = {206.0f, 160.0f};
    t.walls[t.wallCount].pts[2] = {202.0f, 206.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 224.0f};
    ++t.wallCount;

    // Matching left cathedral wing cheek pinching into the hourglass waist above the left upper flipper
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {6.0f, 198.0f};
    t.walls[t.wallCount].pts[1] = {38.0f, 218.0f};
    t.walls[t.wallCount].pts[2] = {6.0f, 240.0f};
    ++t.wallCount;

    addUpperFlipperWithGuide(t, false, 268.0f, 32.0f);
    addUpperFlipperWithGuide(t, true, 252.0f, 32.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {201.0f, 166.0f}, 3.5f, 7.5f, 0.087f, {-0.996f, -0.087f} };
    t.dropTargets[1] = { {199.5f, 183.0f}, 3.5f, 7.5f, 0.087f, {-0.996f, -0.087f} };
    t.dropTargets[2] = { {198.0f, 200.0f}, 3.5f, 7.5f, 0.087f, {-0.996f, -0.087f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {76.0f, 118.0f}, 13.0f, false };
    t.bumpers[1] = { {162.0f, 118.0f}, 13.0f, true };

    t.gearCount = 1;
    t.gears[0] = { {119.0f, 164.0f}, 13.0f, 4.2f, 2.8f, 2.2f };

    // 4-post star diamond anchoring the lower cathedral chamber
    t.posts[t.postCount++] = { {119.0f, 290.0f}, 4.0f, true };
    t.posts[t.postCount++] = { {96.0f, 312.0f}, 3.5f, false };
    t.posts[t.postCount++] = { {142.0f, 312.0f}, 3.5f, false };
    t.posts[t.postCount++] = { {119.0f, 334.0f}, 4.0f, true };

    t.hasWarpPair = true;
    t.warpA = {119.0f, 248.0f};
    t.warpB = {119.0f, 94.0f};
    t.warpRadiusPx = 11.5f;

    t.spinner = { {18.0f, 108.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    setCryptRightRamp(t.ramps[0], t.boardH);
    t.ramps[0].entryCenterPx = {218.0f, 126.0f};
    t.ramps[0].pts[0] = {218.0f, 124.0f};
    setLeftOrbitRamp(t.ramps[1], 20.0f, 126.0f, -3.6f, t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {72.0f, 168.0f};  t.sockets[1] = {166.0f, 168.0f};
    t.sockets[2] = {78.0f, 226.0f};  t.sockets[3] = {160.0f, 226.0f};
    t.sockets[4] = {70.0f, 312.0f};  t.sockets[5] = {168.0f, 312.0f};
    setStandardLeds(t, {218.0f, 144.0f}, {18.0f, 90.0f});
    return t;
}

TableDef buildSunkenReactorTable() {
    // 444px Vertical Split Shaft: vertical oscillating reactor core + flanking turbine baffles
    TableDef t = makeBaseCabinetCore(BiomeId::SunkenReactor, "SUNKEN REACTOR", 444);
    t.bossArenaStyle = BossArenaStyle::GearArena;
    t.rolloverReward = RolloverRewardKind::DefensePostKick;
    addTopLeftPocket(t, HoleKind::Shop, true);
    addSidePocket(t, true, 184.0f, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 152.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 160.0f};
    t.walls[t.wallCount].pts[2] = {22.0f, 218.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 230.0f};
    ++t.wallCount;

    // Angled left & right turbine baffles channeling balls around the vertical reactor core
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {56.0f, 178.0f}; t.walls[t.wallCount].pts[1] = {80.0f, 206.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {182.0f, 214.0f}; t.walls[t.wallCount].pts[1] = {158.0f, 242.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;

    addUpperFlipperWithGuide(t, false, 268.0f, 34.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.5f, 168.0f}, 3.5f, 8.0f, -0.08f, {0.997f, -0.08f} };
    t.dropTargets[1] = { {22.0f, 187.0f}, 3.5f, 8.0f, -0.08f, {0.997f, -0.08f} };
    t.dropTargets[2] = { {23.5f, 206.0f}, 3.5f, 8.0f, -0.08f, {0.997f, -0.08f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {72.0f, 114.0f}, 13.0f, false };
    t.bumpers[1] = { {166.0f, 114.0f}, 13.0f, true };

    t.gearCount = 1;
    t.gears[0] = { {119.0f, 134.0f}, 12.5f, 3.8f, 2.4f, 2.2f };

    // Vertical oscillating reactor core moving up and down the center shaft
    t.movingObstacleCount = 1;
    t.movingObstacles[0] = { {119.0f, 186.0f}, {119.0f, 250.0f}, 11.5f, 2.0f, 0.0f, 3.2f, false };

    t.posts[t.postCount++] = { {119.0f, 294.0f}, 4.5f, true };
    t.posts[t.postCount++] = { {94.0f, 316.0f}, 3.5f, false };
    t.posts[t.postCount++] = { {144.0f, 316.0f}, 3.5f, false };

    t.spinner = { {18.0f, 108.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setCryptRightRamp(t.ramps[0], t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {60.0f, 148.0f};  t.sockets[1] = {176.0f, 144.0f};
    t.sockets[2] = {66.0f, 244.0f};  t.sockets[3] = {176.0f, 272.0f};
    t.sockets[4] = {119.0f, 340.0f}; t.sockets[5] = {119.0f, 368.0f};
    setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 126.0f});
    return t;
}

TableDef buildObsidianVaultTable() {
    // 380px Octagonal Bunker Fortress: chamfered armored upper cheeks + sole horizontal vault guard
    TableDef t = makeBaseCabinetCore(BiomeId::ObsidianVault, "OBSIDIAN VAULT", 380);
    t.bossArenaStyle = BossArenaStyle::OuterBumpers;
    t.rolloverReward = RolloverRewardKind::CoinJackpot;

    // Top-center peaked Vault chamber
    t.walls[t.wallCount].count = 5;
    t.walls[t.wallCount].pts[0] = {98.0f, 110.0f}; t.walls[t.wallCount].pts[1] = {98.0f, 84.0f};
    t.walls[t.wallCount].pts[2] = {119.0f, 74.0f}; t.walls[t.wallCount].pts[3] = {140.0f, 84.0f};
    t.walls[t.wallCount].pts[4] = {140.0f, 110.0f};
    ++t.wallCount;

    // Symmetrical chamfered upper-left & upper-right bunker cheeks (armored octagon silhouette)
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {6.0f, 68.0f};
    t.walls[t.wallCount].pts[1] = {42.0f, 92.0f};
    t.walls[t.wallCount].pts[2] = {6.0f, 116.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {232.0f, 68.0f};
    t.walls[t.wallCount].pts[1] = {196.0f, 92.0f};
    t.walls[t.wallCount].pts[2] = {232.0f, 116.0f};
    ++t.wallCount;

    t.posts[t.postCount++] = { {98.0f, 110.0f}, 2.0f, true };
    t.posts[t.postCount++] = { {140.0f, 110.0f}, 2.0f, true };
    t.posts[t.postCount++] = { {46.0f, 232.0f}, 3.5f, false };
    t.posts[t.postCount++] = { {192.0f, 232.0f}, 3.5f, false };

    t.holes[t.holeCount++] = { {119.0f, 95.0f}, 8.5f, HoleKind::Shop, 3.2f, 12.2f,
                               {98.0f, 106.0f}, {140.0f, 120.0f}, true };
    addSidePocket(t, true, 200.0f, HoleKind::Multiball, true);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {101.0f, 128.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };
    t.dropTargets[1] = { {119.0f, 128.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };
    t.dropTargets[2] = { {137.0f, 128.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {52.0f, 142.0f}, 13.0f, true };
    t.bumpers[1] = { {186.0f, 142.0f}, 13.0f, true };

    // Sole horizontal patrolling Vault Guard directly beneath the top Vault gate
    t.movingObstacleCount = 1;
    t.movingObstacles[0] = { {82.0f, 178.0f}, {156.0f, 178.0f}, 11.0f, 2.3f, 0.0f, 3.4f, true };

    t.spinner = { {18.0f, 168.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setLeftOrbitRamp(t.ramps[0], 24.0f, 134.0f, -4.2f, t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {64.0f, 96.0f};   t.sockets[1] = {174.0f, 96.0f};
    t.sockets[2] = {72.0f, 214.0f};  t.sockets[3] = {119.0f, 216.0f};
    t.sockets[4] = {166.0f, 214.0f}; t.sockets[5] = {119.0f, 266.0f};
    setStandardLeds(t, {24.0f, 150.0f}, {18.0f, 186.0f});
    return t;
}

TableDef buildPlagueWarrenTable() {
    // 348px Cramped Asymmetric Hive: left slingshot only + low-right aggressive bumper + organic rib
    TableDef t = makeBaseCabinetCore(BiomeId::PlagueWarren, "PLAGUE WARREN", 348);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;
    t.baseGravityScale = 1.06f;
    t.rolloverReward = RolloverRewardKind::MultiballFastLock;

    // Asymmetric lower deck: keep left slingshot only; right bay houses an aggressive hive bumper
    t.slingshotCount = 1;

    addSidePocket(t, false, 174.0f, HoleKind::Battle, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 146.0f}; t.walls[t.wallCount].pts[1] = {208.0f, 168.0f};
    t.walls[t.wallCount].pts[2] = {216.0f, 198.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 208.0f};
    ++t.wallCount;

    // Upper-left 43-deg organic tunnel rib deflecting shots diagonally into the right hive cluster
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {34.0f, 82.0f}; t.walls[t.wallCount].pts[1] = {68.0f, 114.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;

    // Lower-right hive deflector rail feeding shots into the low-right bumper
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {186.0f, 212.0f}; t.walls[t.wallCount].pts[1] = {206.0f, 224.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;
    t.posts[t.postCount++] = { {144.0f, 268.0f}, 3.5f, true };

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {216.0f, 156.0f}, 3.5f, 7.5f, 0.72f, {-0.75f, -0.66f} };
    t.dropTargets[1] = { {208.0f, 176.0f}, 3.5f, 7.5f, -0.30f, {-0.95f, 0.30f} };
    t.dropTargets[2] = { {214.0f, 194.0f}, 3.5f, 7.5f, -0.30f, {-0.95f, 0.30f} };

    // 3-bumper asymmetric right cluster + 1 low-right slingshot-replacement bumper
    t.bumperCount = 4;
    t.bumpers[0] = { {122.0f, 106.0f}, 12.5f, true };
    t.bumpers[1] = { {164.0f, 138.0f}, 12.5f, false };
    t.bumpers[2] = { {112.0f, 158.0f}, 12.5f, true };
    t.bumpers[3] = { {176.0f, 244.0f}, 13.0f, false };

    t.spinner = { {18.0f, 108.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setCryptRightRamp(t.ramps[0], t.boardH);
    t.ramps[0].minEntryVyMps = -3.3f;
    t.ramps[0].exitVyMps = 6.8f;

    t.socketCount = 6;
    t.sockets[0] = {64.0f, 152.0f};  t.sockets[1] = {82.0f, 198.0f};
    t.sockets[2] = {119.0f, 206.0f}; t.sockets[3] = {156.0f, 196.0f};
    t.sockets[4] = {114.0f, 246.0f}; t.sockets[5] = {119.0f, 272.0f};
    setStandardLeds(t, {220.0f, 142.0f}, {18.0f, 128.0f});
    return t;
}

TableDef buildFrostSpireTable() {
    // 444px Glacial Zigzag Slalom: symmetrical spiky ice-wedge cheeks + lower ice peak + dual upper flippers
    TableDef t = makeBaseCabinetCore(BiomeId::FrostSpire, "FROST SPIRE", 444);
    t.bossArenaStyle = BossArenaStyle::OuterBumpers;
    t.baseGravityScale = 0.90f;
    t.rolloverReward = RolloverRewardKind::DefensePostKick;
    addTopLeftPocket(t, HoleKind::Shop, true);
    addSidePocket(t, true, 186.0f, HoleKind::Multiball, true);

    // Merged left drop-target bank + spiky left ice wedge cheek (6 pts, all >= 24 deg)
    t.walls[t.wallCount].count = 6;
    t.walls[t.wallCount].pts[0] = {6.0f, 148.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 156.0f};
    t.walls[t.wallCount].pts[2] = {24.0f, 198.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 208.0f};
    t.walls[t.wallCount].pts[4] = {42.0f, 230.0f}; t.walls[t.wallCount].pts[5] = {6.0f, 246.0f};
    ++t.wallCount;

    // Matching spiky right ice wedge cheek below the right Multiball pocket
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {232.0f, 212.0f};
    t.walls[t.wallCount].pts[1] = {196.0f, 230.0f};
    t.walls[t.wallCount].pts[2] = {232.0f, 246.0f};
    ++t.wallCount;

    // Center lower glacial spire peak splitting shots between the two lower flippers
    t.walls[t.wallCount].count = 3;
    t.walls[t.wallCount].pts[0] = {94.0f, 310.0f};
    t.walls[t.wallCount].pts[1] = {119.0f, 294.0f};
    t.walls[t.wallCount].pts[2] = {144.0f, 310.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;

    addUpperFlipperWithGuide(t, false, 266.0f, 32.0f);
    addUpperFlipperWithGuide(t, true, 266.0f, 32.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.0f, 162.0f}, 3.5f, 7.5f, -0.14f, {0.99f, -0.14f} };
    t.dropTargets[1] = { {22.5f, 178.0f}, 3.5f, 7.5f, -0.14f, {0.99f, -0.14f} };
    t.dropTargets[2] = { {25.0f, 194.0f}, 3.5f, 7.5f, -0.14f, {0.99f, -0.14f} };

    // Inverted-Y glacial spire bumpers
    t.bumperCount = 3;
    t.bumpers[0] = { {119.0f, 108.0f}, 13.0f, false };
    t.bumpers[1] = { {86.0f, 156.0f}, 13.0f, true };
    t.bumpers[2] = { {152.0f, 156.0f}, 13.0f, true };

    t.hasWarpPair = true;
    t.warpA = {42.0f, 146.0f};
    t.warpB = {196.0f, 146.0f};
    t.warpRadiusPx = 11.5f;

    t.spinner = { {18.0f, 128.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    WireformRampDef& r = t.ramps[0];
    r.enabled = true; r.entryCenterPx = {218.0f, 122.0f};
    r.entryHalfW = 10.0f; r.entryHalfH = 6.0f;
    r.minEntryVyMps = -3.5f; r.exitVxMps = 0.25f; r.exitVyMps = 6.2f;
    r.ptCount = 10;
    r.pts[0] = {218.0f, 120.0f}; r.pts[1] = {214.0f, 74.0f};
    r.pts[2] = {174.0f, 40.0f};  r.pts[3] = {104.0f, 38.0f};
    r.pts[4] = {46.0f, 64.0f};   r.pts[5] = {58.0f, 132.0f};
    r.pts[6] = {132.0f, 194.0f}; r.pts[7] = {164.0f, 248.0f};
    r.pts[8] = {82.0f, 298.0f};  r.pts[9] = {40.5f, 340.0f};

    t.socketCount = 6;
    t.sockets[0] = {64.0f, 198.0f};  t.sockets[1] = {174.0f, 198.0f};
    t.sockets[2] = {119.0f, 198.0f}; t.sockets[3] = {119.0f, 250.0f};
    t.sockets[4] = {72.0f, 312.0f};  t.sockets[5] = {166.0f, 312.0f};
    setStandardLeds(t, {218.0f, 142.0f}, {18.0f, 142.0f});
    return t;
}

TableDef buildEmberFurnaceTable() {
    // 348px Slingshot-Free Gear Grinder: 0 slingshots, twin lower counter-rotating gears + smelter crucible
    TableDef t = makeBaseCabinetCore(BiomeId::EmberFurnace, "EMBER FURNACE", 348);
    t.bossArenaStyle = BossArenaStyle::GearArena;
    t.rolloverReward = RolloverRewardKind::EmpowerSurge;
    t.slingshotCount = 0;

    t.walls[5].pts[0] = {232.0f, 218.0f};
    t.walls[5].pts[1] = {220.0f, 238.0f};
    t.posts[1].posPx = {220.0f, 238.0f};

    addSidePocket(t, false, 186.0f, HoleKind::Shop, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 134.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 142.0f};
    t.walls[t.wallCount].pts[2] = {216.0f, 178.0f}; t.walls[t.wallCount].pts[3] = {221.0f, 193.8f};
    ++t.wallCount;

    // Twin 40-deg smelter crucible baffles framing the upper furnace mouth
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {62.0f, 156.0f}; t.walls[t.wallCount].pts[1] = {88.0f, 178.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {176.0f, 156.0f}; t.walls[t.wallCount].pts[1] = {150.0f, 178.0f};
    t.walls[t.wallCount].retractInBoss = true;
    ++t.wallCount;

    addUpperFlipperWithGuide(t, true, 200.0f, 28.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {214.0f, 146.0f}, 3.5f, 6.5f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[1] = { {212.0f, 161.0f}, 3.5f, 6.5f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[2] = { {210.0f, 176.0f}, 3.5f, 6.5f, 0.10f, {-0.995f, -0.10f} };

    // 3-bumper upper furnace crown feeding the crucible chute
    t.bumperCount = 3;
    t.bumpers[0] = { {86.0f, 108.0f}, 12.5f, true };
    t.bumpers[1] = { {152.0f, 108.0f}, 12.5f, true };
    t.bumpers[2] = { {119.0f, 146.0f}, 12.5f, false };

    // Twin lower counter-rotating ember gears replacing both lower slingshots
    t.gearCount = 2;
    t.gears[0] = { {64.0f, 246.0f}, 13.0f, 4.0f, 2.8f, 2.4f };
    t.gears[1] = { {174.0f, 246.0f}, 13.0f, -4.0f, 2.8f, 2.4f };

    t.posts[t.postCount++] = { {46.0f, 278.0f}, 3.0f, true };
    t.posts[t.postCount++] = { {192.0f, 278.0f}, 3.0f, true };

    t.spinner = { {18.0f, 134.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    setCryptRightRamp(t.ramps[0], t.boardH);
    t.ramps[0].entryCenterPx = {218.0f, 122.0f};
    t.ramps[0].pts[0] = {218.0f, 120.0f};
    t.ramps[0].minEntryVyMps = -3.4f;
    t.ramps[0].exitVyMps = 6.8f;
    setLeftOrbitRamp(t.ramps[1], 20.0f, 120.0f, -3.4f, t.boardH);
    t.ramps[1].exitVyMps = 6.8f;

    t.socketCount = 6;
    t.sockets[0] = {64.0f, 124.0f};  t.sockets[1] = {174.0f, 124.0f};
    t.sockets[2] = {119.0f, 198.0f}; t.sockets[3] = {94.0f, 224.0f};
    t.sockets[4] = {144.0f, 224.0f}; t.sockets[5] = {119.0f, 264.0f};
    setStandardLeds(t, {218.0f, 134.0f}, {18.0f, 148.0f});
    return t;
}

} // namespace detail
} // namespace data
