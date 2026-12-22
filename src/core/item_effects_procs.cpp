#include "core/item_effects.h"

#include <algorithm>
#include <cmath>

#include "data/balls_data.h"
#include "data/constants.h"

namespace core {
namespace {

bool findCombatTarget(const ItemActionContext& ctx, float srcX, float srcY, float& tx, float& ty) {
    if (!ctx.isEncounterOrBoss || !ctx.boss.isActive()) return false;
    if (ctx.boss.hasActiveBossHull()) {
        tx = ctx.boss.xPx();
        ty = ctx.boss.yPx();
        return true;
    }
    float bestD2 = 1e9f;
    bool found = false;
    for (int m = 0; m < cfg::kMaxMinions; ++m) {
        const auto& mn = ctx.boss.minion(m);
        if (!mn.active) continue;
        const float dx = mn.xPx - srcX, dy = mn.yPx - srcY;
        const float d2 = dx * dx + dy * dy;
        if (d2 < bestD2) { bestD2 = d2; tx = mn.xPx; ty = mn.yPx; found = true; }
    }
    return found;
}

bool findNearestMinionPos(const ItemActionContext& ctx, float srcX, float srcY, float& tx, float& ty) {
    if (!ctx.isEncounterOrBoss || !ctx.boss.isActive()) return false;
    float bestD2 = 1e9f;
    bool found = false;
    for (int m = 0; m < cfg::kMaxMinions; ++m) {
        const auto& mn = ctx.boss.minion(m);
        if (!mn.active) continue;
        const float dx = mn.xPx - srcX, dy = mn.yPx - srcY;
        const float d2 = dx * dx + dy * dy;
        if (d2 < bestD2) { bestD2 = d2; tx = mn.xPx; ty = mn.yPx; found = true; }
    }
    return found;
}

}

void fireRelicTriggers(data::TriggerKind trig, float srcX, float srcY, ItemActionContext& ctx) {
    const int baseProcMult = (ctx.swarmCount >= 4) ? 2 : 1;
    const int bumperOverdriveMult = (trig == data::TriggerKind::OnBumper && ctx.overdriveBoardTimer > 0.0f) ? 2 : 1;
    for (int i = 0; i < ctx.run.relicCount; ++i) {
        const auto* d = data::findItemById(ctx.run.relicIds[i]);
        if (!d) continue;
        const float mk2 = (ctx.slot && isRelicUpgraded(*ctx.slot, i)) ? 1.50f : 1.0f;
        const float scale = mk2 * static_cast<float>(baseProcMult);
        const int procMult = (ctx.slot && isRelicUpgraded(*ctx.slot, i)) ? ((baseProcMult * 3 + 1) / 2) : baseProcMult;
        if (trig == data::TriggerKind::OnDrain && d->id == 172) {
            ctx.run.coins = std::max<int32_t>(0, ctx.run.coins - 2);
        }
        if (d->trigger != trig) continue;
        bool fired = false;
        uint8_t fxTag = 0u;
        float tx = srcX, ty = srcY;
        switch (d->op) {
            case data::EffectOp::BumperCoinMint:
                if ((++ctx.goldMintCounter % 4) == 0) { ctx.addCoinsScaled(1 * procMult); fired = true; }
                break;
            case data::EffectOp::BumperChainArc:
                if (findNearestMinionPos(ctx, srcX, srcY, tx, ty)) {
                    ctx.boss.shockNearestMinion(14 * procMult * bumperOverdriveMult, srcX, srcY, ctx.bus, ctx.bossAccum);
                    fired = true; fxTag = 1u;
                }
                break;
            case data::EffectOp::AutoTurretFire:
                if (findCombatTarget(ctx, srcX, srcY, tx, ty)) {
                    ctx.dealBossOrMinionDmg(static_cast<int>(d->valueA) * procMult, tx, ty, 0x1u);
                    fired = true; fxTag = 2u;
                } else {
                    ctx.addXpScaled(8);
                    ctx.addCoinsScaled(1);
                    fired = true;
                }
                break;
            case data::EffectOp::DrainShockwave:
                if (findCombatTarget(ctx, srcX, srcY, tx, ty)) {
                    ctx.dealBossOrMinionDmg(static_cast<int>(d->valueA) * procMult, tx, ty, 0x2u);
                    fired = true; fxTag = 3u;
                }
                break;
            case data::EffectOp::ProcBonusDmg:
                if (trig == data::TriggerKind::OnFlipper && d->id == 106) {
                    if (!ctx.fromBallFlipperHit && findNearestMinionPos(ctx, srcX, srcY, tx, ty)) {
                        ctx.boss.shockNearestMinion(static_cast<int>(d->valueA) * procMult, srcX, srcY, ctx.bus, ctx.bossAccum);
                        fired = true; fxTag = 1u;
                    }
                } else if (findCombatTarget(ctx, srcX, srcY, tx, ty)) {
                    ctx.dealBossOrMinionDmg(static_cast<int>(d->valueA) * procMult * bumperOverdriveMult, tx, ty, 0x1u);
                    fired = true;
                    fxTag = (d->archetype == data::Archetype::Volt) ? 1u
                          : ((d->rarity == data::ItemRarity::Cursed) ? 3u : 2u);
                } else if (trig == data::TriggerKind::OnRamp || trig == data::TriggerKind::OnDropTarget) {
                    ctx.addXpScaled(8);
                    fired = true;
                }
                break;
            case data::EffectOp::ProcGainCoins: {
                const bool bigEvent = (trig == data::TriggerKind::OnFloorClear || trig == data::TriggerKind::OnBarrierBreak);
                const int raw = std::max(1, static_cast<int>(d->valueA));
                const int amt = bigEvent ? raw : std::min(4, raw);
                ctx.addCoinsScaled(amt * procMult);
                fired = true;
                break;
            }
            case data::EffectOp::ProcGainXp:
                ctx.addXpScaled(static_cast<int>(d->valueA) * procMult);
                fired = true;
                break;
            case data::EffectOp::ProcChargeHand:
                if (d->valueB > 0.0f && ctx.world.comboCount() < static_cast<int>(d->valueB)) break;
                ctx.addCharge((d->valueA * 0.01f) * static_cast<float>(procMult));
                fired = true;
                break;
            case data::EffectOp::ProcSpawnMini:
                if (d->valueB >= 15.0f && ((++ctx.hiveQueenCounter % 15) != 0)) break;
                if (ctx.world.activeBallCount() < cfg::kMaxBalls) {
                    ctx.world.spawnPlayfieldBall(119.0f, 116.0f, ctx.rng.chance(0.5f) ? 2.4f : -2.4f,
                                                 -4.8f, BallType::Mini, false);
                    fired = true;
                }
                break;
            case data::EffectOp::ProcShieldOrSave:
                if (trig == data::TriggerKind::OnDrain) {
                    if (!ctx.warpAnchorUsedFloor) {
                        ctx.warpAnchorUsedFloor = true;
                        ctx.world.spawnPlayfieldBall(119.0f, 220.0f, 0.0f, -11.5f, BallType::Silver, false);
                        ctx.setStatusFmt("WARP ANCHOR SAVED BALL!");
                        fired = true; fxTag = 3u;
                    }
                } else if (d->id == 180) {
                    ctx.world.addKickbackCharge(1);
                    if (ctx.world.ballSaveTimer() < d->valueA) ctx.world.addBallSaveTime(d->valueA - ctx.world.ballSaveTimer());
                    fired = true;
                } else if (d->id == 183) {
                    if (ctx.world.ballSaveTimer() < d->valueA) ctx.world.addBallSaveTime(d->valueA - ctx.world.ballSaveTimer());
                    fired = true;
                } else {
                    ctx.world.triggerCenterPost(d->valueA, ctx.bus);
                    fired = true;
                }
                break;
            case data::EffectOp::ProcBarrierDamage:
                if (ctx.isEncounterOrBoss && ctx.boss.hasActiveBossHull()) {
                    ctx.boss.damageAllBarriers(static_cast<int>(d->valueA), ctx.bus, ctx.bossAccum);
                    findCombatTarget(ctx, srcX, srcY, tx, ty);
                    fired = true; fxTag = 1u;
                }
                break;
            case data::EffectOp::ScaleDmgPerSacrifice:
                ctx.run.baseDamageBonus += static_cast<int>(d->valueA);
                fired = true; fxTag = 3u;
                break;
            case data::EffectOp::StatDreadRatePct:
                if (trig == data::TriggerKind::OnRamp) {
                    ctx.run.dread01 = std::max(0.0f, ctx.run.dread01 - 0.08f);
                    fired = true;
                }
                break;
            case data::EffectOp::VoltBumpers: {
                const int dmg = std::max(1, static_cast<int>(std::lround(d->valueA * scale))) * bumperOverdriveMult;
                ctx.addCharge(d->valueB * 0.01f * scale);
                if (findNearestMinionPos(ctx, srcX, srcY, tx, ty)) {
                    ctx.boss.shockNearestMinion(dmg, srcX, srcY, ctx.bus, ctx.bossAccum);
                } else if (ctx.isEncounterOrBoss && ctx.boss.hasActiveBossHull()) {
                    tx = ctx.boss.xPx();
                    ty = ctx.boss.yPx();
                    ctx.dealBossOrMinionDmg(dmg, tx, ty, 0x1u);
                } else {
                    tx = srcX;
                    ty = std::max(36.0f, srcY - 24.0f);
                }
                fired = true;
                fxTag = 1u;
                break;
            }
            case data::EffectOp::MidasBumpers:
                if (ctx.rng.chance(d->valueA * 0.01f)) {
                    ctx.addCoinsScaled(std::max(1, static_cast<int>(std::lround(d->valueB * scale))));
                    fired = true;
                    fxTag = 4u;
                }
                break;
            case data::EffectOp::VampireFlippers:
                if (ctx.fromBallFlipperHit && ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                    ++ctx.vampireFlipperHits;
                    if (ctx.vampireFlipperHits >= static_cast<int>(d->valueA)) {
                        ctx.vampireFlipperHits = 0;
                        if (!ctx.vampireHealUsedFloor && ctx.run.bossHullHearts < ctx.stats.maxHullHearts) {
                            ctx.vampireHealUsedFloor = true;
                            ctx.run.bossHullHearts += 1;
                            ctx.setStatusFmt("VAMPIRE FLIPPERS: +1 HULL!");
                        } else {
                            const int dmg = std::max(1, static_cast<int>(std::lround(d->valueB * scale)));
                            findCombatTarget(ctx, srcX, srcY, tx, ty);
                            ctx.dealBossOrMinionDmg(dmg, tx, ty, 0x4u);
                            ctx.setStatusFmt("VAMPIRE BITE! %d DMG", dmg);
                        }
                        fired = true;
                        fxTag = 3u;
                    }
                }
                break;
            case data::EffectOp::IgnitionFlippers:
                if (ctx.fromBallFlipperHit) {
                    ctx.ignitionTimer = std::max(ctx.ignitionTimer, d->valueA * mk2);
                    ctx.ignitionBonusPct = std::max(ctx.ignitionBonusPct, d->valueB * mk2);
                    fired = true;
                    fxTag = 5u;
                }
                break;
            case data::EffectOp::RicochetRails: {
                int bestIdx = -1;
                float bestD2 = 1e9f;
                for (int b = 0; b < ctx.world.maxBalls(); ++b) {
                    const BallSnapshot& bs = ctx.world.ball(b);
                    if (!bs.active || !bs.inPlayfield || bs.captured || bs.onRail || bs.rescuing) continue;
                    const float dx = bs.xPx - srcX, dy = bs.yPx - srcY;
                    const float d2 = dx * dx + dy * dy;
                    if (d2 < bestD2) { bestD2 = d2; bestIdx = b; }
                }
                if (bestIdx >= 0) {
                    const BallSnapshot& bs = ctx.world.ball(bestIdx);
                    const float boost = 1.0f + d->valueA * 0.01f * mk2;
                    ctx.world.launchBallVelocity(bestIdx, cfg::pxToM(bs.vxPx) * boost, cfg::pxToM(bs.vyPx) * boost);
                }
                ctx.world.addCombo(std::max(1, static_cast<int>(std::lround(2.0f * mk2))), 4.5f);
                const int dmg = std::max(1, static_cast<int>(std::lround(d->valueB * scale)));
                if (findCombatTarget(ctx, srcX, srcY, tx, ty)) {
                    ctx.dealBossOrMinionDmg(dmg, tx, ty, 0x2u);
                } else {
                    ctx.addXpScaled(8);
                }
                fired = true;
                fxTag = 2u;
                break;
            }
            case data::EffectOp::GravityRails: {
                ctx.floatTimer = std::max(ctx.floatTimer, d->valueA * mk2);
                if (ctx.gravityRailsCd <= 0.0f && ctx.world.activeBallCount() < cfg::kMaxBalls) {
                    const int spawnCount = (mk2 > 1.1f) ? 2 : 1;
                    for (int k = 0; k < spawnCount && ctx.world.activeBallCount() < cfg::kMaxBalls; ++k) {
                        const float side = ((k & 1) == 0) ? 1.0f : -1.0f;
                        const float sx = std::max(26.0f, std::min(212.0f, srcX + side * 10.0f));
                        const float sy = std::max(46.0f, std::min(ctx.world.table().funnelTopYPx - 60.0f, srcY - 6.0f));
                        ctx.world.spawnPlayfieldBall(sx, sy, side * 2.4f, -4.6f, BallType::Mini, false);
                    }
                    ctx.gravityRailsCd = d->valueB;
                }
                fired = true;
                fxTag = 6u;
                break;
            }
            case data::EffectOp::PlasmaKickback:
                break;
            default: break;
        }
        if (fired) {
            ctx.bus.push({EventType::RelicProc, srcX, srcY, 1.0f, static_cast<int>(d->id), fxTag, tx, ty});
        }
    }
    if (trig == data::TriggerKind::OnSacrifice) {
        for (int s = 0; s < cfg::kMaxSockets; ++s) {
            if (static_cast<data::TablePieceKind>(ctx.run.socketPieces[s]) == data::TablePieceKind::BloodAltar) {
                float tx = 119.0f, ty = 120.0f;
                findCombatTarget(ctx, 119.0f, 190.0f, tx, ty);
                ctx.dealBossOrMinionDmg(75 * baseProcMult, tx, ty, 0x4u);
                ctx.run.baseDamageBonus += 6;
                ctx.bus.push({EventType::SocketProc, 119.0f, 190.0f, 1.4f, s,
                              static_cast<uint8_t>(data::TablePieceKind::BloodAltar), tx, ty});
            }
        }
    }
}

void fireKickbackRelics(float srcX, float srcY, ItemActionContext& ctx) {
    const int baseProcMult = (ctx.swarmCount >= 4) ? 2 : 1;
    for (int i = 0; i < ctx.run.relicCount; ++i) {
        const auto* d = data::findItemById(ctx.run.relicIds[i]);
        if (!d || d->op != data::EffectOp::PlasmaKickback) continue;
        const float mk2 = (ctx.slot && isRelicUpgraded(*ctx.slot, i)) ? 1.50f : 1.0f;
        const float scale = mk2 * static_cast<float>(baseProcMult);
        const int dmg = std::max(1, static_cast<int>(std::lround(d->valueA * scale)));
        ctx.addCharge(d->valueB * 0.01f * scale);
        float tx = 119.0f, ty = 150.0f;
        if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
            if (ctx.boss.hasActiveBossHull()) {
                tx = ctx.boss.xPx();
                ty = ctx.boss.yPx();
                ctx.dealBossOrMinionDmg(dmg, tx, ty, 0x1u);
            } else {
                ctx.boss.executeAllMinions(0, ctx.bus, ctx.bossAccum);
            }
        }
        ctx.setStatusFmt("PLASMA KICKBACK! %d DMG", dmg);
        ctx.bus.push({EventType::RelicProc, srcX, srcY, 1.35f, static_cast<int>(d->id), 7u, tx, ty});
    }
}

void applyBallGimmickStep(float dtSec, ItemActionContext& ctx) {
    (void)dtSec;
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(ctx.run.starterBallId));
    if (starter.gimmick != data::BallGimmick::MagnetoTargetSteer) return;
    float tx = 119.0f, ty = 128.0f;
    bool hasTarget = false;
    if (ctx.boss.hasActiveBossHull()) {
        tx = ctx.boss.xPx(); ty = ctx.boss.yPx(); hasTarget = true;
    } else if (ctx.boss.isActive()) {
        for (int m = 0; m < cfg::kMaxMinions; ++m) {
            if (ctx.boss.minion(m).active) { tx = ctx.boss.minion(m).xPx; ty = ctx.boss.minion(m).yPx; hasTarget = true; break; }
        }
    }
    if (!hasTarget) {
        const auto& tbl = ctx.world.table();
        for (int d = 0; d < tbl.dropTargetCount; ++d) {
            if (!ctx.world.dropTargetDown(d)) { tx = tbl.dropTargets[d].centerPx.x; ty = tbl.dropTargets[d].centerPx.y; hasTarget = true; break; }
        }
    }
    if (!hasTarget) return;
    for (int i = 0; i < ctx.world.maxBalls(); ++i) {
        const BallSnapshot& b = ctx.world.ball(i);
        if (!b.active || !b.inPlayfield || b.captured || b.onRail || b.rescuing || b.vyPx >= -40.0f) continue;
        const float dx = tx - b.xPx, dy = ty - b.yPx;
        const float dist = std::hypot(dx, dy);
        if (dist > 14.0f && dist < 130.0f) {
            ctx.world.applyBallImpulse(i, (dx / dist) * 0.032f, (dy / dist) * 0.018f);
        }
    }
}

void triggerSocketPiece(int s, data::TablePieceKind pk, int ballIdx, bool allowEcho, ItemActionContext& ctx) {
    const auto& table = ctx.world.table();
    if (s < 0 || s >= table.socketCount || s >= cfg::kMaxSockets) return;
    const float sx = table.sockets[s].x, sy = table.sockets[s].y;
    const bool hasBall = (ballIdx >= 0 && ballIdx < ctx.world.maxBalls());
    const float vx = hasBall ? ctx.world.ball(ballIdx).vxPx : 0.0f;
    const float vy = hasBall ? ctx.world.ball(ballIdx).vyPx : -220.0f;
    const float spd = std::hypot(vx, vy);
    const float nx = (spd > 10.0f) ? (vx / spd) : 0.0f;
    const float ny = (spd > 10.0f) ? (vy / spd) : -1.0f;
    ctx.socketFlash[s] = 0.28f;
    float tx = sx, ty = std::max(44.0f, sy - 64.0f);
    const bool hasTarget = findCombatTarget(ctx, sx, sy, tx, ty);
    float procInten = hasTarget ? 1.0f : 0.65f;
    bool emitSocketFx = true;

    switch (pk) {
        case data::TablePieceKind::TeslaCoil:
            ctx.socketCooldowns[s] = 0.65f; ctx.addXpScaled(8);
            ctx.dealBossOrMinionDmg(20, tx, ty, 0x1u);
            ctx.bus.push({EventType::SpinnerTick, sx, sy, 1.0f, 1, 2});
            break;
        case data::TablePieceKind::RailBooster:
            ctx.socketCooldowns[s] = 0.65f;
            if (hasBall) {
                const float curMps = cfg::pxToM(spd);
                const float boostSpd = std::max(12.2f, std::min(ctx.world.tuning().ballMaxSpeedMps * 0.92f, curMps + 4.5f));
                ctx.world.launchBallVelocity(ballIdx, nx * boostSpd, ny * boostSpd);
            }
            ctx.world.addCombo(1, 3.0f); ctx.addXpScaled(6); break;
        case data::TablePieceKind::ChainSpinner:
            ctx.socketCooldowns[s] = 0.75f; ctx.world.addCombo(1, 3.0f);
            ctx.addXpScaled(4); ctx.addCharge(0.08f);
            if ((++ctx.socketCounters[s] % 3) == 0) ctx.addCoinsScaled(1);
            ctx.bus.push({EventType::SpinnerTick, sx, sy, 1.0f, 1, 0}); break;
        case data::TablePieceKind::Sawblade:
            ctx.socketCooldowns[s] = 0.55f; ctx.addXpScaled(8);
            ctx.dealBossOrMinionDmg(22 + static_cast<int>(spd * 0.03f), tx, ty, 0x2u);
            ctx.boss.shockNearestMinion(14, sx, sy, ctx.bus, ctx.bossAccum);
            break;
        case data::TablePieceKind::GravWell:
            ctx.socketCooldowns[s] = 0.55f;
            if (hasBall) {
                const float aimX = hasTarget ? tx : table.centerlineX;
                const float aimY = hasTarget ? ty : 86.0f;
                const float dx = aimX - ctx.world.ball(ballIdx).xPx;
                const float dy = std::min(-42.0f, aimY - ctx.world.ball(ballIdx).yPx);
                const float len = std::max(1.0f, std::hypot(dx, dy));
                ctx.world.launchBallVelocity(ballIdx, (dx / len) * 13.8f, (dy / len) * 13.8f);
            }
            ctx.world.addCombo(1, 3.0f);
            ctx.addXpScaled(10); break;
        case data::TablePieceKind::CoinMint:
            ctx.socketCooldowns[s] = 3.50f; ctx.addCoinsScaled(1); ctx.addXpScaled(3); break;
        case data::TablePieceKind::Flamethrower:
            ctx.socketCooldowns[s] = 1.10f; ctx.dealBossOrMinionDmg(34, tx, ty, 0x2u);
            ctx.boss.shockNearestMinion(24, sx, sy, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::EmpEmitter:
            ctx.socketCooldowns[s] = 1.40f;
            ctx.boss.damageAllBarriers(1, ctx.bus, ctx.bossAccum);
            ctx.boss.shockNearestMinion(18, sx, sy, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::PlasmaTurret:
            ctx.socketCooldowns[s] = 2.00f; ctx.dealBossOrMinionDmg(32, tx, ty, 0x1u); break;
        case data::TablePieceKind::MortarPad:
            ctx.socketCooldowns[s] = 0.60f;
            if ((++ctx.socketCounters[s] % 3) == 0) {
                ctx.boss.damageAllBarriers(1, ctx.bus, ctx.bossAccum);
                ctx.dealBossOrMinionDmg(75, tx, ty, 0x4u);
                procInten = 1.65f;
            } else {
                ctx.addXpScaled(6);
                procInten = 0.45f;
            }
            break;
        case data::TablePieceKind::LaserPrism:
            ctx.socketCooldowns[s] = 1.50f; ctx.dealBossOrMinionDmg(48, tx, ty, 0x1u); break;
        case data::TablePieceKind::FrostCoil:
            ctx.socketCooldowns[s] = 2.00f; ctx.boss.applySlow(0.75f, 2.6f); break;
        case data::TablePieceKind::PrismSplitter:
            ctx.socketCooldowns[s] = 7.00f;
            if (ctx.world.activeBallCount() < cfg::kMaxBalls) {
                ctx.world.spawnPlayfieldBall(sx, sy, 2.2f, -4.8f, BallType::Mini, false);
            }
            break;
        case data::TablePieceKind::PinCushion:
            ctx.socketCooldowns[s] = 0.50f;
            if (hasBall) ctx.world.launchBallVelocity(ballIdx, -nx * 11.5f, std::min(-6.5f, -ny * 11.5f));
            ctx.world.addCombo(1, 3.2f); ctx.addXpScaled(6);
            ctx.dealBossOrMinionDmg(14, sx, sy, 0x2u); break;
        case data::TablePieceKind::WarpNode:
            ctx.socketCooldowns[s] = 3.80f;
            if (hasBall) ctx.world.warpBallTo(ballIdx, 119.0f, 54.0f, ctx.rng.rangeFloat(-2.5f, 2.5f), 2.0f);
            break;
        case data::TablePieceKind::Repulsor:
            ctx.socketCooldowns[s] = 1.10f;
            if (hasBall) {
                const float toCenter = std::max(-3.5f, std::min(3.5f, (table.centerlineX - ctx.world.ball(ballIdx).xPx) * 0.045f));
                ctx.world.launchBallVelocity(ballIdx, toCenter, -13.5f);
            }
            ctx.world.addCombo(1, 3.0f); ctx.addXpScaled(8); break;
        case data::TablePieceKind::MagnetPost:
            ctx.socketCooldowns[s] = 0.85f;
            if (hasBall) {
                float tx = table.centerlineX, ty = 92.0f;
                if (ctx.boss.hasActiveBossHull()) {
                    tx = ctx.boss.xPx(); ty = ctx.boss.yPx();
                } else if (table.rampCount > 0 && table.ramps[0].enabled) {
                    tx = table.ramps[0].entryCenterPx.x; ty = table.ramps[0].entryCenterPx.y;
                }
                const float dx = tx - sx, dy = ty - sy;
                const float len = std::max(1.0f, std::hypot(dx, dy));
                ctx.world.launchBallVelocity(ballIdx, (dx / len) * 12.8f, (dy / len) * 12.8f);
            }
            ctx.addXpScaled(5); break;
        case data::TablePieceKind::PhaseGate:
            ctx.socketCooldowns[s] = 0.85f;
            if (hasBall) {
                const float boostSpd = std::max(11.0f, std::min(ctx.world.tuning().ballMaxSpeedMps * 0.90f, cfg::pxToM(spd) + 3.2f));
                ctx.world.launchBallVelocity(ballIdx, nx * boostSpd, ny * boostSpd);
            }
            ctx.addCharge(0.16f); break;
        case data::TablePieceKind::ComboBeacon:
            ctx.socketCooldowns[s] = 1.35f; ctx.world.addCombo(2, 4.5f); ctx.addXpScaled(5); break;
        case data::TablePieceKind::ShieldCap:
            ctx.socketCooldowns[s] = 0.75f;
            if ((++ctx.socketCounters[s] % 3) == 0) {
                ctx.world.addKickbackCharge(1); ctx.world.triggerCenterPost(7.0f, ctx.bus);
            }
            break;
        case data::TablePieceKind::HiveBeacon:
            ctx.socketCooldowns[s] = 0.65f;
            if ((++ctx.socketCounters[s] % 3) == 0) {
                if (ctx.world.activeBallCount() < cfg::kMaxBalls) {
                    ctx.world.spawnPlayfieldBall(sx, sy, ctx.rng.chance(0.5f) ? 2.4f : -2.4f, -5.0f, BallType::Mini, false);
                } else {
                    ctx.dealBossOrMinionDmg(42, sx, sy, 0x2u);
                }
            }
            break;
        case data::TablePieceKind::GoldAnvil:
            ctx.socketCooldowns[s] = 3.50f; ctx.addCoinsScaled(1); break;
        case data::TablePieceKind::XpSiphon:
            ctx.socketCooldowns[s] = 1.00f; ctx.addXpScaled(8); break;
        case data::TablePieceKind::AegisBumper:
            ctx.socketCooldowns[s] = 3.80f;
            if (hasBall) ctx.world.launchBallVelocity(ballIdx, -nx * 8.5f, -11.5f);
            if (ctx.world.ballSaveTimer() < 3.5f) ctx.world.addBallSaveTime(3.5f - ctx.world.ballSaveTimer());
            if (!ctx.world.isKickbackArmed()) ctx.world.addKickbackCharge(1);
            break;
        case data::TablePieceKind::BloodAltar:
            ctx.socketCooldowns[s] = 1.40f; ctx.addXpScaled(8); break;
        case data::TablePieceKind::CursedIdol:
            ctx.socketCooldowns[s] = 1.30f; ctx.addXpScaled(12); break;
        case data::TablePieceKind::VaultPress:
            ctx.socketCooldowns[s] = 1.70f;
            if (ctx.isEncounterOrBoss && ctx.run.coins >= 5) {
                ctx.run.coins -= 5; ctx.dealBossOrMinionDmg(72, tx, ty, 0x4u);
                procInten = 1.35f;
            } else {
                emitSocketFx = false;
            }
            break;
        case data::TablePieceKind::ChronoDial:
            ctx.socketCooldowns[s] = 1.50f; ctx.addCharge(0.14f); break;
        case data::TablePieceKind::Singularity:
            ctx.socketCooldowns[s] = 3.00f; ctx.dealBossOrMinionDmg(85, tx, ty, 0x4u);
            ctx.boss.executeAllMinions(20, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::SovereignCore:
            ctx.socketCooldowns[s] = 1.90f;
            if (allowEcho) {
                const int l = (s + cfg::kMaxSockets - 1) % cfg::kMaxSockets;
                const int r = (s + 1) % cfg::kMaxSockets;
                const auto lp = static_cast<data::TablePieceKind>(ctx.run.socketPieces[l]);
                const auto rp = static_cast<data::TablePieceKind>(ctx.run.socketPieces[r]);
                if (lp != data::TablePieceKind::None && lp != data::TablePieceKind::SovereignCore)
                    triggerSocketPiece(l, lp, ballIdx, false, ctx);
                if (rp != data::TablePieceKind::None && rp != data::TablePieceKind::SovereignCore)
                    triggerSocketPiece(r, rp, ballIdx, false, ctx);
            }
            break;
        default: emitSocketFx = false; break;
    }

    if (ctx.slot && isSocketUpgraded(*ctx.slot, s)) {
        ctx.socketCooldowns[s] *= 0.75f;
        if (hasTarget && ctx.isEncounterOrBoss && ctx.boss.isActive()) {
            ctx.dealBossOrMinionDmg(14, tx, ty, 0x1u);
        } else {
            ctx.addXpScaled(4);
        }
    }

    if (emitSocketFx) {
        ctx.bus.push({EventType::SocketProc, sx, sy, procInten, s, static_cast<uint8_t>(pk), tx, ty});
    }
}

void stepAutoSockets(float dtSec, ItemActionContext& ctx) {
    (void)dtSec;
    if (!ctx.isEncounterOrBoss || !ctx.boss.isActive()) return;
    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        const auto pk = static_cast<data::TablePieceKind>(ctx.run.socketPieces[s]);
        if (pk == data::TablePieceKind::PlasmaTurret && ctx.socketCooldowns[s] <= 0.0f) {
            triggerSocketPiece(s, pk, -1, false, ctx);
        }
    }
}

}
