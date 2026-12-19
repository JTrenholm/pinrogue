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
                    ctx.addCoinsScaled(2);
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
                    ctx.world.addKickbackCharge(1);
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
    ctx.socketFlash[s] = 0.28f;

    switch (pk) {
        case data::TablePieceKind::TeslaCoil:
            ctx.socketCooldowns[s] = 0.65f; ctx.addXpScaled(8);
            ctx.dealBossOrMinionDmg(20, sx, sy, 0x1u);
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
            ctx.socketCooldowns[s] = 0.60f; ctx.world.addCombo(1, 3.0f);
            ctx.addXpScaled(6); ctx.addCoinsScaled(1); ctx.addCharge(0.08f);
            ctx.bus.push({EventType::SpinnerTick, sx, sy, 1.0f, 1, 0}); break;
        case data::TablePieceKind::Sawblade:
            ctx.socketCooldowns[s] = 0.55f; ctx.addXpScaled(8);
            ctx.dealBossOrMinionDmg(22 + static_cast<int>(spd * 0.03f), sx, sy, 0x2u);
            ctx.boss.shockNearestMinion(14, sx, sy, ctx.bus, ctx.bossAccum);
            break;
        case data::TablePieceKind::GravWell:
            ctx.socketCooldowns[s] = 0.65f;
            if (hasBall) {
                const float dx = table.centerlineX - ctx.world.ball(ballIdx).xPx;
                const float len = std::max(1.0f, std::hypot(dx, -48.0f));
                ctx.world.launchBallVelocity(ballIdx, (dx / len) * 11.8f, (-48.0f / len) * 11.8f);
            }
            ctx.addXpScaled(6); break;
        case data::TablePieceKind::CoinMint:
            ctx.socketCooldowns[s] = 1.40f; ctx.addCoinsScaled(2); ctx.addXpScaled(4); break;
        case data::TablePieceKind::Flamethrower:
            ctx.socketCooldowns[s] = 1.15f; ctx.dealBossOrMinionDmg(26, sx, sy, 0x2u);
            ctx.boss.shockNearestMinion(18, sx, sy, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::EmpEmitter:
            ctx.socketCooldowns[s] = 1.40f;
            ctx.boss.damageAllBarriers(1, ctx.bus, ctx.bossAccum);
            ctx.boss.shockNearestMinion(16, sx, sy, ctx.bus, ctx.bossAccum); break;
        case data::TablePieceKind::PlasmaTurret:
            ctx.socketCooldowns[s] = 2.40f; ctx.dealBossOrMinionDmg(20, sx, sy, 0x1u); break;
        case data::TablePieceKind::MortarPad:
            ctx.socketCooldowns[s] = 0.60f;
            if ((++ctx.socketCounters[s] % 3) == 0) ctx.dealBossOrMinionDmg(44, sx, sy, 0x4u);
            else ctx.addXpScaled(6);
            break;
        case data::TablePieceKind::LaserPrism:
            ctx.socketCooldowns[s] = 1.70f; ctx.dealBossOrMinionDmg(30, sx, sy, 0x1u); break;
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
            ctx.socketCooldowns[s] = 0.60f;
            if ((++ctx.socketCounters[s] % 4) == 0) ctx.dealBossOrMinionDmg(22, sx, sy, 0x2u);
            break;
        case data::TablePieceKind::GoldAnvil:
            ctx.socketCooldowns[s] = 1.30f; ctx.addCoinsScaled(2); break;
        case data::TablePieceKind::XpSiphon:
            ctx.socketCooldowns[s] = 1.00f; ctx.addXpScaled(8); break;
        case data::TablePieceKind::AegisBumper:
            ctx.socketCooldowns[s] = 1.40f;
            if (hasBall) ctx.world.launchBallVelocity(ballIdx, -nx * 8.5f, -11.5f);
            ctx.world.addBallSaveTime(3.0f); ctx.world.addKickbackCharge(1); break;
        case data::TablePieceKind::BloodAltar:
            ctx.socketCooldowns[s] = 1.40f; ctx.addXpScaled(8); break;
        case data::TablePieceKind::CursedIdol:
            ctx.socketCooldowns[s] = 1.30f; ctx.addXpScaled(12); break;
        case data::TablePieceKind::VaultPress:
            ctx.socketCooldowns[s] = 1.70f;
            if (ctx.isEncounterOrBoss && ctx.run.coins >= 5) {
                ctx.run.coins -= 5; ctx.dealBossOrMinionDmg(48, sx, sy, 0x4u);
            }
            break;
        case data::TablePieceKind::ChronoDial:
            ctx.socketCooldowns[s] = 1.50f; ctx.addCharge(0.14f); break;
        case data::TablePieceKind::Singularity:
            ctx.socketCooldowns[s] = 3.20f; ctx.dealBossOrMinionDmg(58, sx, sy, 0x4u);
            ctx.boss.executeAllMinions(14, ctx.bus, ctx.bossAccum); break;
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
