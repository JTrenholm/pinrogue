#pragma once

#include <cstdint>

namespace data {

constexpr int kMaxHandCards = 6;
constexpr int kMaxRunRelics = 24;

enum class Archetype : uint8_t {
    None = 0,
    Kinetic,
    Swarm,
    Volt,
    Greed
};

enum class ItemKind : uint8_t {
    ActiveCard = 0,
    PassiveRelic,
    CursedRelic,
    TablePiece,
    Helper
};

enum class ItemDuration : uint8_t {
    OneBall = 0,
    OneBoard,
    FullRun
};

enum class ItemRarity : uint8_t {
    Common = 0,
    Rare,
    Epic,
    Cursed
};

enum class TriggerKind : uint8_t {
    None = 0,
    OnCast,
    OnBumper,
    OnDropTarget,
    OnRollover,
    OnRamp,
    OnSpinner,
    OnDrain,
    OnDive,
    OnBossHit,
    OnBarrierBreak,
    PassiveStat
};

enum class EffectOp : uint8_t {
    None = 0,
    VoltSurge,
    SpawnMiniSplit,
    MagnetField,
    OverclockBall,
    RaiseAegisPost,
    CoinBurstHit,
    SocketTesla,
    SocketBooster,
    SocketSpinner,
    LeadCoreHeavy,
    GlassFlippersCrit,
    DebtCollectorTax,
    DrainShockwave,
    LastStandDmg,
    BumperChainArc,
    BumperCoinMint,
    BarrierStunBonus,
    AutoTurretFire,
    NovaBlast,
    CastTurretSalvo,
    CursedPactCast,
    SocketSawblade,
    SocketGravWell,
    SocketCoinMint
};

enum class TablePieceKind : uint8_t {
    None = 0,
    TeslaCoil,
    RailBooster,
    ChainSpinner,
    Sawblade,
    GravWell,
    CoinMint
};

struct ItemDef {
    uint16_t id = 0;
    const char* name = "";
    const char* cardTag = "";    // <= 10 chars for card art box
    const char* shortDesc = "";  // <= 26 chars for draft/shop UI
    ItemKind kind = ItemKind::PassiveRelic;
    Archetype archetype = Archetype::None;
    ItemDuration duration = ItemDuration::FullRun;
    ItemRarity rarity = ItemRarity::Common;
    TriggerKind trigger = TriggerKind::None;
    EffectOp op = EffectOp::None;
    float valueA = 0.0f;
    float valueB = 0.0f;
    int xpCost = 0;
    int coinCost = 0;
    int metaTokenCost = 0; // 0 = already in starter pool
    uint8_t iconId = 0;    // 0=Volt, 1=Split, 2=Magnet, 3=Piece, 4=Cursed, 5=Relic
    TablePieceKind pieceKind = TablePieceKind::None;
};

inline constexpr ItemDef kItemCatalog[] = {
    // --- 9 ACTIVE CARDS (fill up to the 6-card scrolling carousel) ---
    { 1,  "VOLT BOLT",   "VOLT BOLT",  "UPWARD SURGE + ARC DMG",
      ItemKind::ActiveCard, Archetype::Volt, ItemDuration::FullRun, ItemRarity::Common,
      TriggerKind::OnCast, EffectOp::VoltSurge, 0.28f, 25.0f, 85, 25, 0, 0, TablePieceKind::None },
    { 2,  "MINI SPLIT",  "MINI SPLIT", "SPAWN 1 MINI BALL",
      ItemKind::ActiveCard, Archetype::Swarm, ItemDuration::FullRun, ItemRarity::Common,
      TriggerKind::OnCast, EffectOp::SpawnMiniSplit, 1.0f, 0.0f, 95, 30, 0, 1, TablePieceKind::None },
    { 3,  "MAG FIELD",   "MAG FIELD",  "PULL + HOLD BALL UPPER",
      ItemKind::ActiveCard, Archetype::Kinetic, ItemDuration::FullRun, ItemRarity::Common,
      TriggerKind::OnCast, EffectOp::MagnetField, 1.25f, 0.0f, 90, 25, 0, 2, TablePieceKind::None },
    { 4,  "OVERCLOCK",   "OVERCLOCK",  "1-BALL 1.4X SPD + 2X XP",
      ItemKind::ActiveCard, Archetype::Volt, ItemDuration::OneBall, ItemRarity::Rare,
      TriggerKind::OnCast, EffectOp::OverclockBall, 1.40f, 2.0f, 110, 35, 0, 0, TablePieceKind::None },
    { 5,  "AEGIS POST",  "AEGIS POST", "RAISE CENTER POST + KICK",
      ItemKind::ActiveCard, Archetype::Kinetic, ItemDuration::OneBoard, ItemRarity::Rare,
      TriggerKind::OnCast, EffectOp::RaiseAegisPost, 12.0f, 1.0f, 105, 30, 0, 2, TablePieceKind::None },
    { 6,  "GOLD BURST",  "GOLD BURST", "TURN COMBO INTO COINS",
      ItemKind::ActiveCard, Archetype::Greed, ItemDuration::FullRun, ItemRarity::Rare,
      TriggerKind::OnCast, EffectOp::CoinBurstHit, 4.0f, 15.0f, 115, 35, 10, 5, TablePieceKind::None },
    { 7,  "NOVA BLAST",  "NOVA BLAST", "45 BOSS DMG + SHOCK 2",
      ItemKind::ActiveCard, Archetype::Volt, ItemDuration::FullRun, ItemRarity::Epic,
      TriggerKind::OnCast, EffectOp::NovaBlast, 45.0f, 25.0f, 130, 45, 0, 0, TablePieceKind::None },
    { 8,  "PIN TURRET",  "PIN TURRET", "FIRE 3-SHOT SALVO DMG",
      ItemKind::ActiveCard, Archetype::Swarm, ItemDuration::FullRun, ItemRarity::Rare,
      TriggerKind::OnCast, EffectOp::CastTurretSalvo, 16.0f, 3.0f, 115, 35, 0, 1, TablePieceKind::None },
    { 9,  "CURSED PACT", "PACT",       "85 DMG +25C (+DREAD)",
      ItemKind::ActiveCard, Archetype::Greed, ItemDuration::FullRun, ItemRarity::Cursed,
      TriggerKind::OnCast, EffectOp::CursedPactCast, 85.0f, 25.0f, 110, 30, 0, 4, TablePieceKind::None },

    // --- 6 MOUNTABLE TABLE PIECES (bolt onto the 6 board sockets) ---
    { 10, "TESLA COIL",  "TESLA",      "BOLT ON: ARC BUMPERS +2X",
      ItemKind::TablePiece, Archetype::Volt, ItemDuration::FullRun, ItemRarity::Rare,
      TriggerKind::OnBumper, EffectOp::SocketTesla, 18.0f, 2.0f, 125, 45, 0, 3, TablePieceKind::TeslaCoil },
    { 11, "RAIL BOOST",  "BOOSTER",    "BOLT ON: +35% BALL VEL",
      ItemKind::TablePiece, Archetype::Kinetic, ItemDuration::OneBoard, ItemRarity::Common,
      TriggerKind::PassiveStat, EffectOp::SocketBooster, 1.35f, 12.0f, 105, 35, 0, 3, TablePieceKind::RailBooster },
    { 12, "CHAIN SPIN",  "SPINNER",    "BOLT ON: EXTRA SPIN +1X",
      ItemKind::TablePiece, Archetype::Swarm, ItemDuration::FullRun, ItemRarity::Rare,
      TriggerKind::OnSpinner, EffectOp::SocketSpinner, 10.0f, 1.0f, 120, 40, 0, 3, TablePieceKind::ChainSpinner },
    { 13, "SAWBLADE",    "SAWBLADE",   "BOLT ON: SLASH BOSS+MIN",
      ItemKind::TablePiece, Archetype::Kinetic, ItemDuration::FullRun, ItemRarity::Rare,
      TriggerKind::OnBossHit, EffectOp::SocketSawblade, 20.0f, 1.0f, 125, 45, 0, 3, TablePieceKind::Sawblade },
    { 14, "GRAV WELL",   "GRAV WELL",  "BOLT ON: BEND BALL UP",
      ItemKind::TablePiece, Archetype::Volt, ItemDuration::FullRun, ItemRarity::Rare,
      TriggerKind::PassiveStat, EffectOp::SocketGravWell, 24.0f, 2.2f, 120, 40, 0, 3, TablePieceKind::GravWell },
    { 15, "COIN MINT",   "COIN MINT",  "BOLT ON: +6C PER PASS",
      ItemKind::TablePiece, Archetype::Greed, ItemDuration::FullRun, ItemRarity::Common,
      TriggerKind::PassiveStat, EffectOp::SocketCoinMint, 6.0f, 0.0f, 105, 35, 0, 3, TablePieceKind::CoinMint },

    // --- 3 CURSED RELICS (high-risk strategic trade-offs) ---
    { 20, "LEAD CORE",   "CURSED",     "+35% MASS / +180% BOSS",
      ItemKind::CursedRelic, Archetype::Kinetic, ItemDuration::FullRun, ItemRarity::Cursed,
      TriggerKind::PassiveStat, EffectOp::LeadCoreHeavy, 1.35f, 2.80f, 140, 50, 0, 4, TablePieceKind::None },
    { 21, "GLASS FLIP",  "CURSED",     "-25% FLIP / 3X TIP CRIT",
      ItemKind::CursedRelic, Archetype::Volt, ItemDuration::OneBoard, ItemRarity::Cursed,
      TriggerKind::PassiveStat, EffectOp::GlassFlippersCrit, 0.75f, 3.00f, 120, 40, 0, 4, TablePieceKind::None },
    { 22, "DEBT TAX",    "CURSED",     "-5C/10S / +1X PER 50C",
      ItemKind::CursedRelic, Archetype::Greed, ItemDuration::FullRun, ItemRarity::Cursed,
      TriggerKind::PassiveStat, EffectOp::DebtCollectorTax, 5.0f, 50.0f, 125, 45, 0, 4, TablePieceKind::None },

    // --- 6 PASSIVE RELICS & HELPERS ---
    { 30, "PHOENIX",     "PHOENIX",    "DRAIN/DIVE BLASTS BOSS",
      ItemKind::PassiveRelic, Archetype::Swarm, ItemDuration::FullRun, ItemRarity::Rare,
      TriggerKind::OnDrain, EffectOp::DrainShockwave, 45.0f, 1.0f, 115, 35, 0, 5, TablePieceKind::None },
    { 31, "LAST STAND",  "LAST STND",  "BALL 3: +80% ALL DAMAGE",
      ItemKind::PassiveRelic, Archetype::Kinetic, ItemDuration::FullRun, ItemRarity::Common,
      TriggerKind::PassiveStat, EffectOp::LastStandDmg, 1.80f, 0.0f, 95, 30, 0, 5, TablePieceKind::None },
    { 32, "ARC RELAY",   "ARC RELAY",  "BUMPERS SHOCK MINIONS",
      ItemKind::PassiveRelic, Archetype::Volt, ItemDuration::FullRun, ItemRarity::Common,
      TriggerKind::OnBumper, EffectOp::BumperChainArc, 14.0f, 0.0f, 100, 30, 0, 5, TablePieceKind::None },
    { 33, "GOLD MINT",   "GOLD MINT",  "BUMPERS DROP +3 COINS",
      ItemKind::PassiveRelic, Archetype::Greed, ItemDuration::FullRun, ItemRarity::Common,
      TriggerKind::OnBumper, EffectOp::BumperCoinMint, 3.0f, 0.0f, 90, 25, 0, 5, TablePieceKind::None },
    { 34, "SHATTER",     "SHATTER",    "BREAK SHIELD = 3S STUN",
      ItemKind::PassiveRelic, Archetype::Kinetic, ItemDuration::OneBoard, ItemRarity::Rare,
      TriggerKind::OnBarrierBreak, EffectOp::BarrierStunBonus, 3.0f, 20.0f, 110, 35, 0, 5, TablePieceKind::None },
    { 35, "AUTO TURRET", "AUTO-TUR",   "ROLLOVERS FIRE CANNON",
      ItemKind::Helper, Archetype::Swarm, ItemDuration::OneBoard, ItemRarity::Epic,
      TriggerKind::OnRollover, EffectOp::AutoTurretFire, 18.0f, 2.0f, 135, 50, 15, 1, TablePieceKind::None }
};

inline constexpr int kItemCatalogCount = static_cast<int>(sizeof(kItemCatalog) / sizeof(kItemCatalog[0]));

inline const ItemDef* findItemById(uint16_t id) {
    for (int i = 0; i < kItemCatalogCount; ++i) {
        if (kItemCatalog[i].id == id) return &kItemCatalog[i];
    }
    return nullptr;
}

struct SynergyBonusDef {
    Archetype archetype = Archetype::None;
    const char* name = "";
    const char* tier2Desc = "";
    const char* tier4Desc = "";
};

inline constexpr SynergyBonusDef kSynergies[4] = {
    { Archetype::Kinetic, "KINETIC", "+25% VEL DMG",     "1-HIT BARRIERS" },
    { Archetype::Swarm,   "SWARM",   "+1 MINI ON LOCK",  "ON-HIT PROCS 2X" },
    { Archetype::Volt,    "VOLT",    "COMBO DECAY -35%", "ARC EVERY 3 HITS" },
    { Archetype::Greed,   "GREED",   "+1% DMG / 5 COIN", "+35% LEGEND CONV" }
};

} // namespace data
