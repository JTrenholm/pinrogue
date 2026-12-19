#include "data/tables_data.h"

#include <algorithm>
#include <cmath>

namespace data {
namespace detail {

TableDef buildCosmicCoreTable() {
    // 444px 4-Flipper Staggered Stations: open outer orbits feeding dual upper flippers + cross-shot targets
    TableDef t = makeBaseCabinetCore(BiomeId::CosmicCore, "COSMIC CORE", 444);
    t.bossArenaStyle = BossArenaStyle::GrandArena;
    t.baseGravityScale = 0.92f;
    t.rolloverReward = RolloverRewardKind::EmpowerSurge;
    addTopLeftPocket(t, HoleKind::Shop, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    // Right drop bank cleanly aligned across from the left upper flipper
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 152.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 160.0f};
    t.walls[t.wallCount].pts[2] = {218.0f, 212.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 222.0f};
    ++t.wallCount;

    addUpperFlipperWithGuide(t, false, 268.0f, 34.0f);
    addUpperFlipperWithGuide(t, true, 254.0f, 34.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {216.0f, 166.0f}, 3.5f, 7.5f, 0.08f, {-0.997f, -0.08f} };
    t.dropTargets[1] = { {214.0f, 185.0f}, 3.5f, 7.5f, 0.08f, {-0.997f, -0.08f} };
    t.dropTargets[2] = { {212.0f, 204.0f}, 3.5f, 7.5f, 0.08f, {-0.997f, -0.08f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {78.0f, 118.0f}, 12.5f, false };
    t.bumpers[1] = { {160.0f, 118.0f}, 12.5f, true };

    t.gearCount = 1;
    t.gears[0] = { {119.0f, 162.0f}, 13.0f, 4.0f, 2.6f, 2.1f };

    // Left cross-shot warp target for the right upper flipper -> drops onto the Cosmic Core gear
    t.hasWarpPair = true;
    t.warpA = {44.0f, 186.0f};
    t.warpB = {119.0f, 102.0f};
    t.warpRadiusPx = 11.5f;

    t.spinner = { {18.0f, 146.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setCryptRightRamp(t.ramps[0], t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {72.0f, 174.0f};  t.sockets[1] = {166.0f, 174.0f};
    t.sockets[2] = {119.0f, 214.0f}; t.sockets[3] = {76.0f, 296.0f};
    t.sockets[4] = {162.0f, 296.0f}; t.sockets[5] = {119.0f, 344.0f};
    setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 162.0f});
    return t;
}

TableDef buildSunkenReactorTable() {
    // 444px Center Bash Toy: upper reactor bay + left upper flipper aimed directly at right drop bank
    TableDef t = makeBaseCabinetCore(BiomeId::SunkenReactor, "SUNKEN REACTOR", 444);
    t.bossArenaStyle = BossArenaStyle::GearArena;
    t.baseGravityScale = 0.92f;
    t.rolloverReward = RolloverRewardKind::DefensePostKick;
    addTopLeftPocket(t, HoleKind::Shop, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    // Right drop bank aligned across the sweep arc of the left upper flipper
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 174.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 182.0f};
    t.walls[t.wallCount].pts[2] = {218.0f, 236.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 246.0f};
    ++t.wallCount;

    // Symmetrical containment baffles framing the upper reactor bay
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].retractInBoss = true;
    t.walls[t.wallCount].pts[0] = {62.0f, 178.0f}; t.walls[t.wallCount].pts[1] = {76.0f, 198.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].retractInBoss = true;
    t.walls[t.wallCount].pts[0] = {176.0f, 178.0f}; t.walls[t.wallCount].pts[1] = {162.0f, 198.0f};
    ++t.wallCount;

    addUpperFlipperWithGuide(t, false, 268.0f, 34.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {216.0f, 190.0f}, 3.5f, 7.5f, 0.09f, {-0.996f, -0.09f} };
    t.dropTargets[1] = { {214.0f, 209.0f}, 3.5f, 7.5f, 0.09f, {-0.996f, -0.09f} };
    t.dropTargets[2] = { {212.0f, 228.0f}, 3.5f, 7.5f, 0.09f, {-0.996f, -0.09f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {68.0f, 120.0f}, 12.5f, false };
    t.bumpers[1] = { {170.0f, 120.0f}, 12.5f, true };

    // Vertical oscillating reactor core tucked cleanly inside the upper bash bay
    t.movingObstacleCount = 1;
    t.movingObstacles[0] = { {119.0f, 116.0f}, {119.0f, 152.0f}, 11.0f, 1.8f, 0.0f, 2.8f, false };

    t.gearCount = 1;
    t.gears[0] = { {119.0f, 198.0f}, 12.5f, 3.6f, 2.4f, 2.0f };

    t.spinner = { {18.0f, 152.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setCryptRightRamp(t.ramps[0], t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {68.0f, 240.0f};  t.sockets[1] = {170.0f, 240.0f};
    t.sockets[2] = {119.0f, 256.0f}; t.sockets[3] = {76.0f, 312.0f};
    t.sockets[4] = {162.0f, 312.0f}; t.sockets[5] = {119.0f, 348.0f};
    setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 168.0f});
    return t;
}

TableDef buildObsidianVaultTable() {
    // 380px Center Fortress Bash: boss-retracting Vault chamber + tight Vault Guard + open outer orbits
    TableDef t = makeBaseCabinetCore(BiomeId::ObsidianVault, "OBSIDIAN VAULT", 380);
    t.bossArenaStyle = BossArenaStyle::OuterBumpers;
    t.rolloverReward = RolloverRewardKind::CoinJackpot;

    // Peaked top-center Vault fortress (retracts cleanly for Boss & Bonus Room arenas)
    t.walls[t.wallCount].count = 5;
    t.walls[t.wallCount].retractInBoss = true;
    t.walls[t.wallCount].pts[0] = {98.0f, 130.0f}; t.walls[t.wallCount].pts[1] = {98.0f, 106.0f};
    t.walls[t.wallCount].pts[2] = {119.0f, 96.0f}; t.walls[t.wallCount].pts[3] = {140.0f, 106.0f};
    t.walls[t.wallCount].pts[4] = {140.0f, 130.0f};
    ++t.wallCount;

    t.posts[t.postCount++] = { {98.0f, 130.0f}, 2.0f, true };
    t.posts[t.postCount++] = { {140.0f, 130.0f}, 2.0f, true };

    t.holes[t.holeCount++] = { {119.0f, 116.0f}, 8.5f, HoleKind::Shop, 3.2f, 12.2f,
                               {98.0f, 124.0f}, {140.0f, 138.0f}, true };
    addTopRightPocket(t, HoleKind::Multiball, true);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {101.0f, 158.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };
    t.dropTargets[1] = { {119.0f, 158.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };
    t.dropTargets[2] = { {137.0f, 158.0f}, 3.5f, 7.5f, 1.5708f, {0.0f, 1.0f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {56.0f, 136.0f}, 12.5f, true };
    t.bumpers[1] = { {182.0f, 146.0f}, 12.5f, true };

    // Compact Vault Guard patrolling tightly beneath the drop targets
    t.movingObstacleCount = 1;
    t.movingObstacles[0] = { {92.0f, 190.0f}, {146.0f, 190.0f}, 10.5f, 2.0f, 0.0f, 2.8f, true };

    t.spinner = { {220.0f, 142.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setLeftOrbitRamp(t.ramps[0], 22.0f, 134.0f, -3.8f, t.boardH);

    t.socketCount = 6;
    t.sockets[0] = {58.0f, 94.0f};   t.sockets[1] = {56.0f, 188.0f};
    t.sockets[2] = {182.0f, 188.0f}; t.sockets[3] = {74.0f, 234.0f};
    t.sockets[4] = {164.0f, 234.0f}; t.sockets[5] = {119.0f, 268.0f};
    setStandardLeds(t, {22.0f, 150.0f}, {220.0f, 160.0f});
    return t;
}

TableDef buildPlagueWarrenTable() {
    // 348px Asymmetric Hive Grinder: inner left scoop, left drop bank, left ramp, upper-right hive + Brood Slider
    TableDef t = makeBaseCabinetCore(BiomeId::PlagueWarren, "PLAGUE WARREN", 348);
    t.bossArenaStyle = BossArenaStyle::CleanOpen;
    t.baseGravityScale = 1.06f;
    t.rolloverReward = RolloverRewardKind::MultiballFastLock;

    // Inner-left brood scoop leaving a wide 30px left outer orbit
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {36.0f, 128.0f}; t.walls[t.wallCount].pts[1] = {36.0f, 88.0f};
    t.walls[t.wallCount].pts[2] = {64.0f, 98.0f};  t.walls[t.wallCount].pts[3] = {64.0f, 116.0f};
    ++t.wallCount;
    t.posts[t.postCount++] = { {36.0f, 128.0f}, 2.0f, false };
    t.posts[t.postCount++] = { {64.0f, 116.0f}, 2.0f, true };
    t.holes[t.holeCount++] = { {50.0f, 108.0f}, 8.5f, HoleKind::Battle, 3.6f, 12.8f,
                               {36.0f, 126.0f}, {64.0f, 116.0f}, true };

    addTopRightPocket(t, HoleKind::Multiball, true);

    // Left-wall drop bank (distinct from NeonCasino's right drop bank)
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 148.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 156.0f};
    t.walls[t.wallCount].pts[2] = {22.0f, 194.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 202.0f};
    ++t.wallCount;

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.0f, 160.0f}, 3.5f, 6.0f, -0.10f, {0.995f, -0.10f} };
    t.dropTargets[1] = { {22.0f, 175.0f}, 3.5f, 6.0f, -0.10f, {0.995f, -0.10f} };
    t.dropTargets[2] = { {24.0f, 190.0f}, 3.5f, 6.0f, -0.10f, {0.995f, -0.10f} };

    // Asymmetric upper-right 3-bumper hive nest
    t.bumperCount = 3;
    t.bumpers[0] = { {118.0f, 110.0f}, 12.0f, true };
    t.bumpers[1] = { {164.0f, 116.0f}, 12.0f, false };
    t.bumpers[2] = { {144.0f, 154.0f}, 12.0f, true };

    // Fast diagonal Brood Slider guarding the right hive exit
    t.movingObstacleCount = 1;
    t.movingObstacles[0] = { {176.0f, 178.0f}, {194.0f, 156.0f}, 10.0f, 2.2f, 0.0f, 2.8f, true };

    t.spinner = { {220.0f, 142.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setLeftOrbitRamp(t.ramps[0], 20.0f, 124.0f, -3.3f, t.boardH);
    t.ramps[0].exitVyMps = 6.8f;

    // Evenly spaced sockets (>42px apart, zero overlap)
    t.socketCount = 6;
    t.sockets[0] = {92.0f, 156.0f};  t.sockets[1] = {54.0f, 196.0f};
    t.sockets[2] = {104.0f, 198.0f}; t.sockets[3] = {148.0f, 200.0f};
    t.sockets[4] = {190.0f, 206.0f}; t.sockets[5] = {119.0f, 238.0f};
    setStandardLeds(t, {20.0f, 138.0f}, {220.0f, 158.0f});
    return t;
}

TableDef buildFrostSpireTable() {
    // 444px Crystal Cathedral Dual Slalom: twin inner shoulder scoops (30px outer orbits) + dual upper flippers + warps
    TableDef t = makeBaseCabinetCore(BiomeId::FrostSpire, "FROST SPIRE", 444);
    t.bossArenaStyle = BossArenaStyle::OuterBumpers;
    t.baseGravityScale = 0.90f;
    t.rolloverReward = RolloverRewardKind::DefensePostKick;

    // Inner left & right crystal shoulder scoops leaving wide 30px outer orbits
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {36.0f, 128.0f}; t.walls[t.wallCount].pts[1] = {36.0f, 88.0f};
    t.walls[t.wallCount].pts[2] = {64.0f, 98.0f};  t.walls[t.wallCount].pts[3] = {64.0f, 116.0f};
    ++t.wallCount;
    t.posts[t.postCount++] = { {36.0f, 128.0f}, 2.0f, false };
    t.posts[t.postCount++] = { {64.0f, 116.0f}, 2.0f, true };
    t.holes[t.holeCount++] = { {50.0f, 107.0f}, 8.5f, HoleKind::Shop, 3.2f, 13.0f,
                               {36.0f, 126.0f}, {64.0f, 116.0f}, true };

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {202.0f, 128.0f}; t.walls[t.wallCount].pts[1] = {202.0f, 88.0f};
    t.walls[t.wallCount].pts[2] = {174.0f, 98.0f};  t.walls[t.wallCount].pts[3] = {174.0f, 116.0f};
    ++t.wallCount;
    t.posts[t.postCount++] = { {202.0f, 128.0f}, 2.0f, false };
    t.posts[t.postCount++] = { {174.0f, 116.0f}, 2.0f, true };
    t.holes[t.holeCount++] = { {188.0f, 107.0f}, 8.5f, HoleKind::Multiball, -3.2f, 13.0f,
                               {174.0f, 116.0f}, {202.0f, 126.0f}, true };

    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {6.0f, 158.0f};  t.walls[t.wallCount].pts[1] = {16.0f, 166.0f};
    t.walls[t.wallCount].pts[2] = {22.0f, 218.0f}; t.walls[t.wallCount].pts[3] = {6.0f, 228.0f};
    ++t.wallCount;

    // Open mid-table cross-shot highway between both upper flippers, warps & drop bank

    addUpperFlipperWithGuide(t, false, 266.0f, 34.0f);
    addUpperFlipperWithGuide(t, true, 266.0f, 34.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {20.0f, 174.0f}, 3.5f, 7.5f, -0.09f, {0.996f, -0.09f} };
    t.dropTargets[1] = { {22.0f, 192.0f}, 3.5f, 7.5f, -0.09f, {0.996f, -0.09f} };
    t.dropTargets[2] = { {24.0f, 210.0f}, 3.5f, 7.5f, -0.09f, {0.996f, -0.09f} };

    t.bumperCount = 3;
    t.bumpers[0] = { {119.0f, 114.0f}, 12.5f, false };
    t.bumpers[1] = { {80.0f, 162.0f}, 12.5f, true };
    t.bumpers[2] = { {158.0f, 162.0f}, 12.5f, true };

    t.hasWarpPair = true;
    t.warpA = {44.0f, 160.0f};
    t.warpB = {194.0f, 160.0f};
    t.warpRadiusPx = 11.5f;

    t.spinner = { {18.0f, 138.0f}, 10.0f, 5.0f };
    t.rampCount = 1;
    setCryptRightRamp(t.ramps[0], t.boardH);
    t.ramps[0].minEntryVyMps = -3.5f;

    t.socketCount = 6;
    t.sockets[0] = {119.0f, 194.0f}; t.sockets[1] = {119.0f, 250.0f};
    t.sockets[2] = {74.0f, 304.0f};  t.sockets[3] = {164.0f, 304.0f};
    t.sockets[4] = {119.0f, 326.0f}; t.sockets[5] = {119.0f, 358.0f};
    setStandardLeds(t, {220.0f, 144.0f}, {18.0f, 122.0f});
    return t;
}

TableDef buildEmberFurnaceTable() {
    // 348px Fast Slingshot-Free Brawl: left upper flipper firing cleanly across to right drop bank + upper gears
    TableDef t = makeBaseCabinetCore(BiomeId::EmberFurnace, "EMBER FURNACE", 348);
    t.bossArenaStyle = BossArenaStyle::GearArena;
    t.rolloverReward = RolloverRewardKind::EmpowerSurge;
    t.slingshotCount = 0;

    t.walls[5].pts[0] = {232.0f, 224.0f};
    t.walls[5].pts[1] = {220.0f, 240.0f};
    t.posts[1].posPx = {220.0f, 240.0f};

    addTopLeftPocket(t, HoleKind::Shop, true);
    addTopRightPocket(t, HoleKind::Multiball, true);

    // Right drop bank positioned cleanly across the sweep arc of the left upper flipper
    t.walls[t.wallCount].count = 4;
    t.walls[t.wallCount].pts[0] = {232.0f, 148.0f}; t.walls[t.wallCount].pts[1] = {222.0f, 156.0f};
    t.walls[t.wallCount].pts[2] = {218.0f, 192.0f}; t.walls[t.wallCount].pts[3] = {232.0f, 200.0f};
    ++t.wallCount;

    // Sleek steep lower feed rails tucked cleanly beneath upper-flipper return path
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {52.0f, 236.0f}; t.walls[t.wallCount].pts[1] = {66.0f, 258.0f};
    ++t.wallCount;
    t.walls[t.wallCount].count = 2;
    t.walls[t.wallCount].pts[0] = {186.0f, 236.0f}; t.walls[t.wallCount].pts[1] = {172.0f, 258.0f};
    ++t.wallCount;

    addUpperFlipperWithGuide(t, false, 198.0f, 28.0f);

    t.dropTargetCount = 3;
    t.dropTargets[0] = { {216.0f, 160.0f}, 3.5f, 6.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[1] = { {214.0f, 174.0f}, 3.5f, 6.0f, 0.10f, {-0.995f, -0.10f} };
    t.dropTargets[2] = { {212.0f, 188.0f}, 3.5f, 6.0f, 0.10f, {-0.995f, -0.10f} };

    t.bumperCount = 2;
    t.bumpers[0] = { {96.0f, 106.0f}, 12.0f, true };
    t.bumpers[1] = { {142.0f, 106.0f}, 12.0f, true };

    // Twin upper-side ember gears keeping the entire cross-shot highway & lower deck unobstructed
    t.gearCount = 2;
    t.gears[0] = { {72.0f, 148.0f}, 12.0f, 3.6f, 2.5f, 2.1f };
    t.gears[1] = { {166.0f, 148.0f}, 12.0f, -3.6f, 2.5f, 2.1f };

    t.spinner = { {18.0f, 154.0f}, 10.0f, 5.0f };
    t.rampCount = 2;
    setCryptRightRamp(t.ramps[0], t.boardH);
    t.ramps[0].entryCenterPx = {220.0f, 120.0f};
    t.ramps[0].pts[0] = {220.0f, 118.0f};
    t.ramps[0].minEntryVyMps = -3.4f;
    t.ramps[0].exitVyMps = 6.8f;
    setLeftOrbitRamp(t.ramps[1], 20.0f, 120.0f, -3.4f, t.boardH);
    t.ramps[1].exitVyMps = 6.8f;

    t.socketCount = 6;
    t.sockets[0] = {119.0f, 146.0f}; t.sockets[1] = {68.0f, 196.0f};
    t.sockets[2] = {170.0f, 196.0f}; t.sockets[3] = {119.0f, 196.0f};
    t.sockets[4] = {94.0f, 234.0f};  t.sockets[5] = {144.0f, 234.0f};
    setStandardLeds(t, {220.0f, 132.0f}, {18.0f, 170.0f});
    return t;
}

} // namespace detail
} // namespace data




