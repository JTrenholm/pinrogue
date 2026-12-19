#include "core/item_effects.h"

#include <algorithm>
#include <cmath>

#include "data/balls_data.h"
#include "data/constants.h"

namespace core {

void fireRelicTriggers(data::TriggerKind trig, float srcX, float srcY, ItemActionContext& ctx) {
    const int procMult = (ctx.swarmCount >= 4) ? 2 : 1;
    for (int i = 0; i < ctx.run.relicCount; ++i) {
        const auto* d = data::findItemById(ctx.run.relicIds[i]);
        if (!d) continue;
        if (trig == data::TriggerKind::OnDrain && d->id == 172) {
            ctx.run.coins = std::max<int32_t>(0, ctx.run.coins - 2);
        }
        if (d->trigger != trig) continue;
        switch (d->op) {
            case data::EffectOp::BumperCoinMint:
                if ((++ctx.goldMintCounter % 2) == 0) ctx.addCoinsScaled(1 * procMult);
                break;
            case data::EffectOp::BumperChainArc:
                if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                    ctx.boss.shockNearestMinion(14 * procMult, srcX, srcY, ctx.bus, ctx.bossAccum);
                }
                break;
            case data::EffectOp::AutoTurretFire:
                if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                    ctx.dealBossOrMinionDmg(18 * procMult, srcX, srcY, 0x1u);
                } else {
                    ctx.addXpScaled(12);
                    ctx.addCoinsScaled(3);
                }
                break;
            case data::EffectOp::DrainShockwave:
                ctx.dealBossOrMinionDmg(static_cast<int>(d->valueA) * procMult, srcX, srcY, 0x2u);
                break;
            case data::EffectOp::ProcBonusDmg:
                if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                    ctx.dealBossOrMinionDmg(static_cast<int>(d->valueA) * procMult, srcX, srcY, 0x1u);
                } else if (trig == data::TriggerKind::OnRamp || trig == data::TriggerKind::OnDropTarget) {
                    ctx.addXpScaled(8);
                }
                break;
            case data::EffectOp::ProcGainCoins:
                ctx.addCoinsScaled(static_cast<int>(d->valueA) * procMult);
                break;
            case data::EffectOp::ProcGainXp:
                ctx.addXpScaled(static_cast<int>(d->valueA) * procMult);
                break;
            case data::EffectOp::ProcChargeHand:
                if (d->valueB > 0.0f && ctx.world.comboCount() < static_cast<int>(d->valueB)) break;
                ctx.addCharge((d->valueA * 0.01f) * static_cast<float>(procMult));
                break;
            case data::EffectOp::ProcSpawnMini:
                if (d->valueB >= 15.0f && ((++ctx.hiveQueenCounter % 15) != 0)) break;
                if (ctx.world.activeBallCount() < cfg::kMaxBalls) {
                    ctx.world.spawnPlayfieldBall(119.0f, 116.0f, ctx.rng.chance(0.5f) ? 2.4f : -2.4f,
                                                 -4.8f, BallType::Mini, false);
                }
                break;
            case data::EffectOp::ProcShieldOrSave:
                if (trig == data::TriggerKind::OnDrain) {
                    if (!ctx.warpAnchorUsedFloor) {
                        ctx.warpAnchorUsedFloor = true;
                        ctx.world.spawnPlayfieldBall(119.0f, 220.0f, 0.0f, -11.5f, BallType::Silver, false);
                        ctx.setStatusFmt("WARP ANCHOR SAVED BALL!");
                    }
                } else if (d->id == 180) {
                    ctx.world.setKickbackArmed(true);
                    ctx.world.addBallSaveTime(d->valueA);
                } else if (d->id == 183) {
                    ctx.world.addBallSaveTime(d->valueA);
                } else {
                    ctx.world.triggerCenterPost(d->valueA, ctx.bus);
                }
                break;
            case data::EffectOp::ProcBarrierDamage:
                if (ctx.isEncounterOrBoss && ctx.boss.isActive()) {
                    ctx.boss.damageAllBarriers(static_cast<int>(d->valueA), ctx.bus, ctx.bossAccum);
                }
                break;
            case data::EffectOp::ScaleDmgPerSacrifice:
                ctx.run.baseDamageBonus += static_cast<int>(d->valueA);
                break;
            case data::EffectOp::StatDreadRatePct:
                if (trig == data::TriggerKind::OnFloorClear) {
                    ctx.run.dread01 = std::max(0.0f, ctx.run.dread01 - 0.20f);
                }
                break;
            default: break;
        }
    }
    if (trig == data::TriggerKind::OnSacrifice) {
        for (int s = 0; s < cfg::kMaxSockets; ++s) {
            if (static_cast<data::TablePieceKind>(ctx.run.socketPieces[s]) == data::TablePieceKind::BloodAltar) {
                ctx.dealBossOrMinionDmg(40 * procMult, 119.0f, 190.0f, 0x4u);
                ctx.run.baseDamageBonus += 4;
            }
        }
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
    ctx.socketFlash[s] = 0.25f;

    switch (pk) {
        case data::TablePieceKind::TeslaCoil:
            ctx.socketCooldowns[s] = 0.70f; ctx.addXpScaled(6);
            ctx.dealBossOrMinionDmg(18, sx, sy, 0x1u);
            ctx.bus.push({EventType::SpinnerTick, sx, sy, 1.0f, 1, 2});
            break;
        case data::TablePieceKind::RailBooster:
            ctx.socketCooldowns[s] = 0.65f;
            if (hasBall) ctx.world.boostBallVelocity(ballIdx, nx, ny, 1.5f, 0.95f);
            ctx.addXpScaled(4); break;
        case data::TablePieceKind::ChainSpinner:
            ctx.socketCooldowns[s] = 0.65f; ctx.world.addCombo(1, 2.6f);
            ctx.addXpScaled(5); ctx.addCoinsScaled(1); ctx.addCharge(0.04f);
            ctx.bus.push({EventType::SpinnerTick, sx, sy, 1.0f, 1, 0}); break;
        case data::TablePieceKind::Sawblade:
            ctx.socketCooldowns[s] = 0.55f; ctx.addXpScaled(8);
            ctx.dealBossOrMinionDmg(20 + static_cast<int>(spd * 0.03f), sx, sy, 0x2u);
            ctx.boss.shockNearestMinion(12, sx, sy, ctx.bus, ctx.bossAccum);
            break;
        case data::TablePieceKind::GravWell:
            ctx.socketCooldowns[s] = 0.45f;
            if (hasBall) {
                const float dx = table.centerlineX - ctx.world.ball(ballIdx).xPx;
                const float len = std::max(1.0f, std::hypot(dx, -28.0f));
                ctx.world.boostBallVelocity(ballIdx, dx / len, -28.0f / len, 2.2f, 0.95f);
            }
            ctx.addXpScaled(4); break;
        case data::TablePieceKind::CoinMint:
            ctx.socketCooldowns[s] = 1.50f; ctx.addCoinsScaled(2); ctx.addXpScaled(3); break;
        case data::TablePieceKind::Flamethrower:
            ctx.socketCooldowns[s] = 1.20f; ctx.dealBossOrMinionDmg(24, sx, sy, 0x2u);
            ctx.boss.shockNearestMinion(16, sx, sy, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::EmpEmitter:
            ctx.socketCooldowns[s] = 1.50f;
            ctx.boss.damageAllBarriers(1, ctx.bus, ctx.bossAccum);
            ctx.boss.shockNearestMinion(14, sx, sy, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::PlasmaTurret:
            ctx.socketCooldowns[s] = 2.50f; ctx.dealBossOrMinionDmg(18, sx, sy, 0x1u); break;
        case data::TablePieceKind::MortarPad:
            ctx.socketCooldowns[s] = 0.65f;
            if ((++ctx.socketCounters[s] % 3) == 0) ctx.dealBossOrMinionDmg(40, sx, sy, 0x4u);
            else ctx.addXpScaled(4);
            break;
        case data::TablePieceKind::LaserPrism:
            ctx.socketCooldowns[s] = 1.80f; ctx.dealBossOrMinionDmg(28, sx, sy, 0x1u); break;
        case data::TablePieceKind::FrostCoil:
            ctx.socketCooldowns[s] = 2.00f; ctx.boss.applySlow(0.75f, 2.5f); break;
        case data::TablePieceKind::PrismSplitter:
            ctx.socketCooldowns[s] = 7.00f;
            if (ctx.world.activeBallCount() < cfg::kMaxBalls) {
                ctx.world.spawnPlayfieldBall(sx, sy, 2.2f, -4.8f, BallType::Mini, false);
            }
            break;
        case data::TablePieceKind::PinCushion:
            ctx.socketCooldowns[s] = 0.45f;
            if (hasBall) ctx.world.boostBallVelocity(ballIdx, -nx, -ny, 2.1f, 0.95f);
            ctx.world.addCombo(1, 2.6f); break;
        case data::TablePieceKind::WarpNode:
            ctx.socketCooldowns[s] = 4.00f;
            if (hasBall) ctx.world.warpBallTo(ballIdx, 119.0f, 54.0f, ctx.rng.rangeFloat(-2.5f, 2.5f), 2.0f);
            break;
        case data::TablePieceKind::Repulsor:
            ctx.socketCooldowns[s] = 1.40f;
            if (hasBall) ctx.world.boostBallVelocity(ballIdx, 0.0f, -1.0f, 2.4f, 0.95f);
            ctx.addXpScaled(5); break;
        case data::TablePieceKind::MagnetPost:
            ctx.socketCooldowns[s] = 0.90f;
            if (hasBall && ctx.boss.hasActiveBossHull()) {
                const float dx = ctx.boss.xPx() - sx, dy = ctx.boss.yPx() - sy;
                const float len = std::max(1.0f, std::hypot(dx, dy));
                ctx.world.boostBallVelocity(ballIdx, dx / len, dy / len, 2.0f, 0.95f);
            }
            break;
        case data::TablePieceKind::PhaseGate:
            ctx.socketCooldowns[s] = 0.90f;
            if (hasBall) ctx.world.boostBallVelocity(ballIdx, nx, ny, 1.2f, 0.95f);
            ctx.addCharge(0.08f); break;
        case data::TablePieceKind::ComboBeacon:
            ctx.socketCooldowns[s] = 1.50f; ctx.world.addCombo(1, 4.0f); break;
        case data::TablePieceKind::ShieldCap:
            ctx.socketCooldowns[s] = 0.80f;
            if ((++ctx.socketCounters[s] % 4) == 0) {
                ctx.world.setKickbackArmed(true); ctx.world.triggerCenterPost(6.0f, ctx.bus);
            }
            break;
        case data::TablePieceKind::HiveBeacon:
            ctx.socketCooldowns[s] = 0.65f;
            if ((++ctx.socketCounters[s] % 5) == 0) ctx.dealBossOrMinionDmg(18, sx, sy, 0x2u);
            break;
        case data::TablePieceKind::GoldAnvil:
            ctx.socketCooldowns[s] = 1.30f; ctx.addCoinsScaled(2); break;
        case data::TablePieceKind::XpSiphon:
            ctx.socketCooldowns[s] = 1.20f; ctx.addXpScaled(4); break;
        case data::TablePieceKind::AegisBumper:
            ctx.socketCooldowns[s] = 1.60f;
            if (hasBall) ctx.world.boostBallVelocity(ballIdx, -nx, -1.0f, 1.8f, 0.95f);
            ctx.world.addBallSaveTime(2.5f); break;
        case data::TablePieceKind::BloodAltar:
            ctx.socketCooldowns[s] = 1.50f; ctx.addXpScaled(6); break;
        case data::TablePieceKind::CursedIdol:
            ctx.socketCooldowns[s] = 1.40f; ctx.addXpScaled(10); break;
        case data::TablePieceKind::VaultPress:
            ctx.socketCooldowns[s] = 1.80f;
            if (ctx.isEncounterOrBoss && ctx.run.coins >= 5) {
                ctx.run.coins -= 5; ctx.dealBossOrMinionDmg(45, sx, sy, 0x4u);
            }
            break;
        case data::TablePieceKind::ChronoDial:
            ctx.socketCooldowns[s] = 1.60f; ctx.addCharge(0.06f); break;
        case data::TablePieceKind::Singularity:
            ctx.socketCooldowns[s] = 3.50f; ctx.dealBossOrMinionDmg(55, sx, sy, 0x4u);
            ctx.boss.executeAllMinions(12, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::SovereignCore:
            ctx.socketCooldowns[s] = 2.00f;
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
        default: break;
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

} // namespace core
