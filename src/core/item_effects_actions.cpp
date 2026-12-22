#include "core/item_effects.h"

#include <algorithm>
#include <cmath>

#include "data/constants.h"

namespace core {
namespace {

const BallSnapshot* findMainBall(const PinballWorld& world) {
    const BallSnapshot* best = nullptr;
    for (int i = 0; i < world.maxBalls(); ++i) {
        const BallSnapshot& b = world.ball(i);
        if (b.active && b.inPlayfield && !b.captured && (!best || b.yPx > best->yPx)) best = &b;
    }
    return best;
}

void execCardBody(int handIdx, const data::ItemDef& def, float mk2, bool allowMirror, ItemActionContext& ctx) {
    const BallSnapshot* primary = findMainBall(ctx.world);
    const auto& kick = ctx.world.table().kickoutSpawnPx;
    const float fx = primary ? primary->xPx : kick.x;
    const float fy = primary ? primary->yPx : kick.y;
    const auto scaleI = [mk2](float v) { return std::max(1, static_cast<int>(std::lround(v * mk2))); };

    switch (def.op) {
        case data::EffectOp::VoltSurge:
            if (ctx.world.activeBallCount() == 0) ctx.world.spawnPlayfieldBall(ctx.world.table().centerlineX, 220.0f, 0.0f, -9.0f, BallType::Volt);
            ctx.voltTimer = def.valueA;
            if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                if (def.id == 42) ctx.boss.executeAllMinions(0, ctx.bus, ctx.bossAccum);
                ctx.dealBossOrMinionDmg(scaleI(def.valueB), fx, fy, 0x1u);
                ctx.setStatusFmt("%s!", def.cardTag);
            } else ctx.setStatusFmt("%s!", def.cardTag);
            break;
        case data::EffectOp::SpawnMiniSplit: {
            const int n = std::max(1, static_cast<int>(def.valueA));
            for (int k = 0; k < n && ctx.world.activeBallCount() < cfg::kMaxBalls; ++k) {
                const float side = ((k & 1) == 0) ? 1.0f : -1.0f;
                const float sx = primary ? std::max(24.0f, std::min(214.0f, fx + side * 12.0f)) : kick.x;
                ctx.world.spawnPlayfieldBall(sx, primary ? std::max(44.0f, fy - 4.0f) : kick.y,
                                             side * 2.6f, -4.8f, BallType::Mini, false);
            }
            ctx.setStatusFmt("SPLIT +%d MINI!", n);
            break;
        }
        case data::EffectOp::MagnetField:
            ctx.magnetTimer = def.valueA * mk2;
            ctx.setStatusFmt("MAGNET FIELD!");
            break;
        case data::EffectOp::OverclockBall:
            ctx.overclockActive = true;
            if (def.id == 58) ctx.world.setKickbackArmed(true);
            ctx.setStatusFmt("OVERCLOCK ACTIVE!");
            break;
        case data::EffectOp::RaiseAegisPost:
            ctx.world.triggerCenterPost(def.valueA * mk2, ctx.bus);
            ctx.world.setKickbackArmed(true);
            ctx.setStatusFmt("AEGIS + KICKBACK!");
            break;
        case data::EffectOp::CoinBurstHit: {
            const int gain = std::min(28, std::max(static_cast<int>(def.valueB), ctx.world.comboCount() * scaleI(def.valueA)));
            ctx.addCoinsScaled(gain);
            if (def.id == 64) ctx.addCharge(0.30f * mk2, handIdx);
            if (def.id == 68) ctx.overclockActive = true;
            ctx.setStatusFmt("%s! +%dC", def.cardTag, gain);
            break;
        }
        case data::EffectOp::NovaBlast:
            ctx.addXpScaled(20);
            if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                ctx.dealBossOrMinionDmg(scaleI(def.valueA), fx, fy, 0x1u);
                ctx.boss.shockNearestMinion(scaleI(def.valueB), fx, fy, ctx.bus, ctx.bossAccum);
                ctx.boss.shockNearestMinion(scaleI(def.valueB), fx, fy, ctx.bus, ctx.bossAccum);
            } else ctx.world.addCombo(2, 4.0f);
            if (def.id == 46) ctx.addCharge(0.25f * mk2, handIdx);
            ctx.setStatusFmt("%s! %dD", def.cardTag, scaleI(def.valueA));
            break;
        case data::EffectOp::CastTurretSalvo: {
            const int shotDmg = scaleI(def.valueA), shots = std::max(1, static_cast<int>(def.valueB));
            if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                ctx.dealBossOrMinionDmg(shotDmg * shots, ctx.boss.xPx(), ctx.boss.yPx(), 0x2u);
                ctx.boss.shockNearestMinion(shotDmg, fx, fy, ctx.bus, ctx.bossAccum);
            } else { ctx.addXpScaled(10); ctx.addCoinsScaled(2); ctx.world.addCombo(2, 4.0f); }
            ctx.setStatusFmt("SALVO %dX%dD!", shots, shotDmg);
            break;
        }
        case data::EffectOp::CursedPactCast: {
            const int coins = std::min(30, std::max(0, static_cast<int>(std::lround(def.valueB * mk2))));
            if (coins > 0) ctx.addCoinsScaled(coins);
            const float dreadAdd = (def.id == 73) ? 0.25f : ((def.id == 69) ? 0.20f : 0.18f);
            if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                ctx.dealBossOrMinionDmg(scaleI(def.valueA), fx, fy, 0x4u);
            } else ctx.addXpScaled(48);
            ctx.run.dread01 = std::min(0.95f, ctx.run.dread01 + dreadAdd);
            ctx.setStatusFmt("%s! +%dC", def.cardTag, coins);
            break;
        }
        case data::EffectOp::CardComboLightning: {
            const int stacks = std::max(1, ctx.world.comboCount() / std::max(1, static_cast<int>(def.valueB)));
            const int dmg = scaleI(def.valueA * static_cast<float>(stacks));
            if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                ctx.dealBossOrMinionDmg(dmg, ctx.boss.xPx(), ctx.boss.yPx(), 0x1u);
                ctx.boss.shockNearestMinion(dmg / 2, fx, fy, ctx.bus, ctx.bossAccum);
            } else ctx.addXpScaled(12 + stacks * 4);
            ctx.setStatusFmt("%s! %d DMG", def.cardTag, dmg);
            break;
        }
        case data::EffectOp::CardRailgunShot:
            if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                if (def.valueB >= 2.0f) {
                    ctx.boss.damageAllBarriers(static_cast<int>(def.valueB), ctx.bus, ctx.bossAccum);
                    if (def.id == 47) ctx.boss.stunBoss(2.2f);
                }
                if (def.id == 55) {
                    ctx.boss.shockNearestMinion(scaleI(35.0f), fx, fy, ctx.bus, ctx.bossAccum);
                    ctx.boss.shockNearestMinion(scaleI(35.0f), fx, fy, ctx.bus, ctx.bossAccum);
                }
                ctx.dealBossOrMinionDmg(scaleI(def.valueA), ctx.boss.xPx(), ctx.boss.yPx(), 0x4u);
            } else ctx.addXpScaled(28);
            ctx.setStatusFmt("%s! %d DMG", def.cardTag, scaleI(def.valueA));
            break;
        case data::EffectOp::CardBulletTime:
            ctx.bulletTimeTimer = std::max(ctx.bulletTimeTimer, def.valueA * mk2);
            ctx.boss.applySlow(0.50f, def.valueA * mk2);
            if (def.id == 79) ctx.run.dread01 = std::max(0.0f, ctx.run.dread01 - 0.30f);
            ctx.setStatusFmt("BULLET TIME %.0FS!", def.valueA * mk2);
            break;
        case data::EffectOp::CardBribeBreak:
            if (def.valueA > 0.0f) {
                const int cost = static_cast<int>(def.valueA);
                if (!ctx.boss.hasActiveBossHull()) {
                    ctx.setStatusFmt("NO BOSS ACTIVE");
                } else if (ctx.run.coins >= cost) {
                    ctx.run.coins -= cost;
                    const int broken = ctx.boss.damageAllBarriers(static_cast<int>(def.valueB) + 2, ctx.bus, ctx.bossAccum);
                    ctx.boss.stunBoss(2.5f);
                    ctx.setStatusFmt(broken > 0 ? "BRIBE! SHIELDS BROKEN" : "BRIBE! BOSS STUNNED");
                } else ctx.setStatusFmt("NEED %dC FOR BRIBE", cost);
            } else {
                const int dmg = std::max(15, static_cast<int>(std::lround(static_cast<float>(ctx.run.coins) * def.valueB * mk2)));
                ctx.dealBossOrMinionDmg(dmg, fx, fy, 0x4u);
                ctx.setStatusFmt("MIDAS! %d DMG", dmg);
            }
            break;
        case data::EffectOp::CardCloneMinis: {
            int spawned = 0;
            const int target = (def.id == 48)
                ? std::max(2, ctx.world.inPlayfieldBallCount())
                : std::max(1, static_cast<int>(def.valueA));
            for (int i = 0; i < target && ctx.world.activeBallCount() < cfg::kMaxBalls; ++i) {
                ctx.world.spawnPlayfieldBall(fx + ((i & 1) ? 10.0f : -10.0f), std::max(46.0f, fy - 4.0f),
                                             (i & 1) ? 2.5f : -2.5f, -5.0f, BallType::Mini, false);
                ++spawned;
            }
            if (def.id == 52) ctx.dealBossOrMinionDmg(scaleI(def.valueB), fx, fy, 0x1u);
            ctx.setStatusFmt("CLONED +%d MINI!", spawned);
            break;
        }
        case data::EffectOp::CardOverloadSockets: {
            const int repeats = (def.valueA >= 1.9f) ? 2 : 1;
            int fired = 0;
            for (int rep = 0; rep < repeats; ++rep) {
                for (int s = 0; s < cfg::kMaxSockets; ++s) {
                    const auto pk = static_cast<data::TablePieceKind>(ctx.run.socketPieces[s]);
                    if (pk != data::TablePieceKind::None) { triggerSocketPiece(s, pk, -1, false, ctx); ++fired; }
                }
            }
            if (def.id == 45 && fired > 0) ctx.dealBossOrMinionDmg(scaleI(15.0f * static_cast<float>(fired)), fx, fy, 0x1u);
            if (def.valueB > 0.0f) ctx.dealBossOrMinionDmg(scaleI(def.valueB), fx, fy, 0x2u);
            ctx.setStatusFmt("SOCKETS OVERLOADED!");
            break;
        }
        case data::EffectOp::CardSiphonShield:
            ctx.world.triggerCenterPost(def.valueA * mk2, ctx.bus);
            ctx.world.setKickbackArmed(true);
            ctx.floatTimer = std::max(ctx.floatTimer, 3.0f);
            if (def.valueB > 0.0f) ctx.dealBossOrMinionDmg(scaleI(def.valueB), fx, fy, 0x1u);
            ctx.setStatusFmt("SHIELD + RECALL!");
            break;
        case data::EffectOp::CardGambleWild: {
            const int roll = ctx.rng.rangeInt(0, 2);
            if (roll == 0) {
                const int gain = std::min(55, scaleI(def.valueB));
                ctx.addCoinsScaled(gain);
                ctx.setStatusFmt("JACKPOT! +%d COINS", gain);
            } else if (roll == 1) {
                ctx.dealBossOrMinionDmg(scaleI(38.0f * def.valueA), fx, fy, 0x4u);
                ctx.setStatusFmt("JACKPOT! %d NUKE", scaleI(38.0f * def.valueA));
            } else {
                if (ctx.world.activeBallCount() < cfg::kMaxBalls) {
                    ctx.world.spawnPlayfieldBall(119.0f, 118.0f, 2.2f, -5.0f, BallType::Mini, false);
                }
                ctx.setStatusFmt("JACKPOT! FREE MINI");
            }
            break;
        }
        case data::EffectOp::CardMirrorLast:
            if (allowMirror && ctx.lastCastCardId != 0 && ctx.lastCastCardId != def.id) {
                if (const auto* prev = data::findItemById(ctx.lastCastCardId)) {
                    execCardBody(handIdx, *prev, mk2, false, ctx);
                    return;
                }
            }
            ctx.addCharge(0.55f, handIdx);
            ctx.setStatusFmt("ECHO: +45%% CARD BOOST!");
            break;
        case data::EffectOp::CardExecuteMinions: {
            const int k = ctx.boss.executeAllMinions(scaleI(def.valueA), ctx.bus, ctx.bossAccum);
            if (def.valueB >= 1.0f && ctx.run.bossHullHearts < ctx.stats.maxHullHearts) {
                ctx.run.bossHullHearts += 1;
            }
            ctx.setStatusFmt("EXECUTED %d MINIONS!", k);
            break;
        }
        case data::EffectOp::CardDreadNuke: {
            const int dreadPct = static_cast<int>(std::lround(ctx.run.dread01 * 100.0f));
            const int dmg = scaleI(def.valueA + static_cast<float>(dreadPct) * def.valueB);
            ctx.dealBossOrMinionDmg(dmg, ctx.boss.xPx(), ctx.boss.yPx(), 0x4u);
            ctx.setStatusFmt("DREAD NUKE! %dD", dmg);
            break;
        }
        case data::EffectOp::CardChargeAll:
            ctx.addCharge((def.valueA * 0.012f) * mk2, handIdx);
            if (def.valueB > 0.0f) ctx.run.dread01 = std::min(0.95f, ctx.run.dread01 + def.valueB * 0.01f);
            ctx.setStatusFmt("NEXT CARD BOOSTED!");
            break;
        case data::EffectOp::CardHullPatch:
            if (ctx.run.coins >= static_cast<int>(def.valueA) && ctx.run.bossHullHearts < ctx.stats.maxHullHearts) {
                ctx.run.coins -= static_cast<int>(def.valueA);
                ctx.run.bossHullHearts += 1;
                ctx.setStatusFmt("VAULT KEY: +1 HULL!");
            } else {
                ctx.world.addBallSaveTime(5.0f);
                ctx.setStatusFmt("VAULT KEY: +5S SAVE");
            }
            break;
        case data::EffectOp::CardGravityFloat:
            ctx.floatTimer = std::max(ctx.floatTimer, def.valueA * mk2);
            ctx.setStatusFmt("LOW-G FLOAT!");
            break;
        case data::EffectOp::CardOverdriveBoard: {
            const float dur = def.valueA * mk2;
            ctx.overdriveBoardTimer = std::max(ctx.overdriveBoardTimer, dur);
            ctx.world.setKickbackArmed(true);
            ctx.setStatusFmt("OVERDRIVE BOARD! %.0FS", dur);
            break;
        }
        default: break;
    }
}

}

void executeActiveCard(int handIdx, const data::ItemDef& def, bool isMk2, ItemActionContext& ctx) {
    const float basePwr = (isMk2 ? 1.50f : 1.0f) * ctx.stats.cardPowerMult;
    const float mult = (def.op == data::EffectOp::CardChargeAll) ? basePwr : (basePwr * (1.0f + ctx.cardPowerBonus01));
    execCardBody(handIdx, def, mult, true, ctx);
    if (def.op != data::EffectOp::CardMirrorLast) ctx.lastCastCardId = def.id;
}

}

