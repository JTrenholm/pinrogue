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

enum class UnlockGate : uint8_t {
    StarterPool = 0,
    MetaShop,
    TrialReward,
    BallMark,
    BiomeMega,
    HardOnly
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
    PassiveStat,
    OnFlipper,
    OnMinionKill,
    OnFloorClear,
    OnSacrifice,
    OnCardCast
};

enum class EffectOp : uint8_t {
    // Existing 25 ops (exact Slice 3.6 order preserved)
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
    SocketCoinMint,
    // New Active Card Primitives
    CardComboLightning,
    CardRailgunShot,
    CardBulletTime,
    CardBribeBreak,
    CardCloneMinis,
    CardOverloadSockets,
    CardSiphonShield,
    CardGambleWild,
    CardMirrorLast,
    CardExecuteMinions,
    CardDreadNuke,
    CardChargeAll,
    CardHullPatch,
    CardGravityFloat,
    // New Socket Piece Primitives
    SocketFlamethrower,
    SocketEmpEmitter,
    SocketPlasmaTurret,
    SocketMortarPad,
    SocketLaserPrism,
    SocketFrostCoil,
    SocketPrismSplitter,
    SocketPinCushion,
    SocketWarpNode,
    SocketRepulsor,
    SocketMagnetPost,
    SocketPhaseGate,
    SocketComboBeacon,
    SocketShieldCap,
    SocketHiveBeacon,
    SocketGoldAnvil,
    SocketXpSiphon,
    SocketAegisBumper,
    SocketBloodAltar,
    SocketCursedIdol,
    SocketVaultPress,
    SocketChronoDial,
    SocketSingularity,
    SocketSovereignCore,
    // Composable Relic / Cursed / Helper Primitives
    StatBossDmgPct,
    StatCritChancePct,
    StatChargeRatePct,
    StatComboWindowPct,
    StatXpMultPct,
    StatCoinMultPct,
    StatDreadRatePct,
    StatBallSpeedScale,
    StatFlipperPower,
    StatExtraPrepOrHull,
    StatShopDiscount,
    ProcBonusDmg,
    ProcGainCoins,
    ProcGainXp,
    ProcChargeHand,
    ProcSpawnMini,
    ProcShieldOrSave,
    ProcBarrierDamage,
    ScaleDmgPerCoin,
    ScaleDmgPerBall,
    ScaleDmgPerCurse,
    ScaleDmgPerDread,
    ScaleDmgPerSacrifice,
    ScaleDmgPerCombo,
    ScaleDmgPerSocket,
    CurseTradeoff
};

enum class TablePieceKind : uint8_t {
    None = 0,
    // Existing 6 (sprites.t3x)
    TeslaCoil,
    RailBooster,
    ChainSpinner,
    Sawblade,
    GravWell,
    CoinMint,
    // New 24 (content.t3x 27..50)
    Flamethrower,
    EmpEmitter,
    PlasmaTurret,
    MortarPad,
    LaserPrism,
    FrostCoil,
    PrismSplitter,
    PinCushion,
    WarpNode,
    Repulsor,
    MagnetPost,
    PhaseGate,
    ComboBeacon,
    ShieldCap,
    HiveBeacon,
    GoldAnvil,
    XpSiphon,
    AegisBumper,
    BloodAltar,
    CursedIdol,
    VaultPress,
    ChronoDial,
    Singularity,
    SovereignCore,
    Count
};

struct ItemDef {
    uint16_t id = 0;
    const char* name = "";
    const char* cardTag = "";    // <= 8 chars for zero-spill carousel
    const char* shortDesc = "";  // <= 25 chars for draft/shop UI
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
    int metaTokenCost = 0;
    uint8_t iconId = 0;          // legacy sprites.t3x fallback
    TablePieceKind pieceKind = TablePieceKind::None;
    int16_t contentIconIdx = -1; // -1 = legacy sprites.t3x, >=0 = content.t3x idx
    UnlockGate unlockGate = UnlockGate::StarterPool;
    bool hardOnly = false;
};

namespace detail {
constexpr ItemDef mkCard(uint16_t id, const char* name, const char* tag, const char* desc,
                         Archetype a, ItemDuration d, ItemRarity r, EffectOp op,
                         float vA, float vB, int xp, int coin, int meta,
                         uint8_t legIco, int16_t cIco, UnlockGate g, bool hard = false) {
    return { id, name, tag, desc, ItemKind::ActiveCard, a, d, r, TriggerKind::OnCast,
             op, vA, vB, xp, coin, meta, legIco, TablePieceKind::None, cIco, g, hard };
}

constexpr ItemDef mkPiece(uint16_t id, const char* name, const char* tag, const char* desc,
                          Archetype a, ItemDuration d, ItemRarity r, TriggerKind t, EffectOp op,
                          float vA, float vB, int xp, int coin, int meta,
                          TablePieceKind pk, int16_t cIco, UnlockGate g, bool hard = false) {
    return { id, name, tag, desc, ItemKind::TablePiece, a, d, r, t,
             op, vA, vB, xp, coin, meta, 3, pk, cIco, g, hard };
}

constexpr ItemDef mkItem(uint16_t id, const char* name, const char* tag, const char* desc,
                         ItemKind k, Archetype a, ItemDuration d, ItemRarity r, TriggerKind t, EffectOp op,
                         float vA, float vB, int xp, int coin, int meta,
                         uint8_t legIco, int16_t cIco, UnlockGate g, bool hard = false) {
    return { id, name, tag, desc, k, a, d, r, t,
             op, vA, vB, xp, coin, meta, legIco, TablePieceKind::None, cIco, g, hard };
}
} // namespace detail

} // namespace data
