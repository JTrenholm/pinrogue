#include "core/item_effects.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>

#include "data/balls_data.h"
#include "data/boss_data.h"
#include "data/constants.h"

namespace core {

void ItemActionContext::setStatusFmt(const char* fmt, ...) const {
    if (!statusBuf || statusSize == 0) return;
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(statusBuf, statusSize, fmt, args);
    va_end(args);
}

void ItemActionContext::addXpScaled(int rawXp) const {
    if (rawXp <= 0) return;
    run.xp += std::max(1, static_cast<int>(std::lround(static_cast<float>(rawXp) * stats.xpMult)));
}

void ItemActionContext::addCoinsScaled(int rawCoins) const {
    if (rawCoins <= 0) return;
    run.coins += std::max(1, static_cast<int>(std::lround(static_cast<float>(rawCoins) * stats.coinMult)));
    if (slot && run.coins > slot->maxCoinsHeld) slot->maxCoinsHeld = run.coins;
}

void ItemActionContext::addCharge(float delta, int skipIdx) const {
    (void)skipIdx;
    if (delta <= 0.0f) return;
    cardPowerBonus01 = std::min(1.0f, cardPowerBonus01 + delta * 0.85f);
    if (!handCharge01) return;
    const int n = std::min<int>(run.handCardCount, data::kMaxHandCards);
    for (int i = 0; i < n; ++i) handCharge01[i] = 1.0f;
}

int ItemActionContext::dealBossOrMinionDmg(int dmg, float x, float y, uint8_t tag) const {
    if (dmg <= 0 || !isEncounterOrBoss || !boss.isActive()) return 0;
    if (boss.hasActiveBossHull()) {
        const int applied = boss.dealExternalDamage(dmg, x, y, tag, bus);
        bossAccum.bossDamageDealt += applied;
        bossAccum.maxSingleHit = std::max(bossAccum.maxSingleHit, applied);
        if (slot && applied > slot->bestSingleHit) slot->bestSingleHit = applied;
        return applied;
    }
    if (boss.shockNearestMinion(0, x, y, bus, bossAccum)) return dmg;
    return 0;
}

bool isItemEligibleForRun(const SaveSlot* slot, const data::ItemDef& item, bool isHardOrInfinite) {
    if (item.hardOnly) {
        if (!isHardOrInfinite || !slot || !slot->hardModeUnlocked) return false;
        return core::isItemUnlocked(*slot, item.id);
    }
    if (item.unlockGate == data::UnlockGate::StarterPool) return true;
    return slot && core::isItemUnlocked(*slot, item.id);
}

uint16_t biomeMegaSignatureItem(data::BiomeId biome) {
    switch (biome) {
        case data::BiomeId::ArcadeCrypt:      return 144;
        case data::BiomeId::ClockworkFoundry: return 83;
        case data::BiomeId::NeonCasino:       return 158;
        case data::BiomeId::VoidObservatory:  return 89;
        case data::BiomeId::CosmicCore:       return 116;
        case data::BiomeId::SunkenReactor:    return 173;
        case data::BiomeId::ObsidianVault:    return 101;
        case data::BiomeId::PlagueWarren:     return 95;
        case data::BiomeId::FrostSpire:       return 86;
        case data::BiomeId::EmberFurnace:     return 96;
        default:                              return 144;
    }
}

void unlockBiomeMegaRewards(SaveSlot& slot, data::BiomeId biome, ChallengeToastQueue& toasts) {
    const uint16_t primaryId = biomeMegaSignatureItem(biome);
    if (!core::isItemUnlocked(slot, primaryId)) {
        core::unlockItem(slot, primaryId);
        if (const auto* d = data::findItemById(primaryId)) {
            char detail[kUnlockToastTextLen]{};
            std::snprintf(detail, sizeof(detail), "%s -> %s", data::biomeShortName(biome), d->name);
            toasts.push("MEGA UNLOCK!", detail);
        }
    }
    if (biome == data::BiomeId::ClockworkFoundry) core::unlockItem(slot, 61);
    else if (biome == data::BiomeId::NeonCasino) core::unlockItem(slot, 67);
}

void unlockBaseHardItems(SaveSlot& slot) {
    static constexpr uint16_t kBaseHardIds[] = {
        177, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200
    };
    for (uint16_t id : kBaseHardIds) core::unlockItem(slot, id);
}

int countCursedItems(const ActiveRunSave& run) {
    int c = 0;
    for (int i = 0; i < run.relicCount; ++i) {
        if (const auto* d = data::findItemById(run.relicIds[i])) {
            if (d->kind == data::ItemKind::CursedRelic || d->rarity == data::ItemRarity::Cursed) ++c;
        }
    }
    for (int i = 0; i < run.handCardCount; ++i) {
        if (const auto* d = data::findItemById(run.handCardIds[i])) {
            if (d->rarity == data::ItemRarity::Cursed) ++c;
        }
    }
    return c;
}

RunComputedStats computeRunStats(const ActiveRunSave& run, const SaveSlot* slot,
                                 const PinballWorld& world,
                                 int kin, int swm, int vlt, int grd,
                                 float bulletTimeTimer,
                                 float gamblerDmgMult, float gamblerCoinMult) {
    (void)swm;
    RunComputedStats st{};
    const auto& starter = data::getStarterBallDef(static_cast<data::StarterBallId>(run.starterBallId));
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(run.currentMutatorId));
    const bool sovereign = (starter.gimmick == data::BallGimmick::SovereignSynergyBoost);
    st.synergyBoostMult = sovereign ? 1.5f : 1.0f;
    st.cursedCount = countCursedItems(run);
    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        if (run.socketPieces[s] != 0) ++st.mountedSocketCount;
    }

    st.xpMult = mut.xpMult * (slot ? (1.0f + 0.08f * static_cast<float>(slot->metaLevels[0])) : 1.0f);
    st.coinMult = mut.coinMult * starter.coinYieldMult * gamblerCoinMult *
                  (slot ? (1.0f + 0.08f * static_cast<float>(slot->metaLevels[1])) : 1.0f);
    st.dreadRateMult = mut.dreadRateMult;
    st.comboWindowMult = starter.comboWindowScale;
    st.bossDmgMult = gamblerDmgMult;

    if (starter.gimmick == data::BallGimmick::ObsidianCursedCrit) st.critChance01 += 0.50f;
    else if (starter.gimmick == data::BallGimmick::VampireHullHeal) st.xpMult *= 0.75f;
    else if (starter.gimmick == data::BallGimmick::ChronoSlowDread) {
        st.dreadRateMult *= 0.60f;
        st.maxHullHearts = 2;
    } else if (starter.gimmick == data::BallGimmick::BloodstarCurseCrit) {
        st.critChance01 += 0.35f * static_cast<float>(st.cursedCount);
        st.ballSpeedScale *= (1.0f + 0.15f * static_cast<float>(st.cursedCount));
    } else if (starter.gimmick == data::BallGimmick::AlchemistEcho) {
        st.cardEchoChance01 += 0.35f;
    } else if (starter.gimmick == data::BallGimmick::MerchantCoinPower) {
        st.bossDmgMult *= (1.0f + std::min(1.50f, static_cast<float>(run.coins) * 0.0025f));
    } else if (starter.gimmick == data::BallGimmick::JuggernautDreadFury) {
        st.maxHullHearts = 2;
        st.dreadRateMult *= 1.40f;
        if (run.dread01 >= 0.50f) st.bossDmgMult *= 1.65f;
    } else if (starter.gimmick == data::BallGimmick::OverdriveRampAccel) {
        const int ramps = std::min<int>(10, std::max<int>(0, static_cast<int>(run.runRampsCleared)));
        st.bossDmgMult *= (1.0f + 0.12f * static_cast<float>(ramps));
        st.ballSpeedScale *= (1.0f + 0.025f * static_cast<float>(ramps));
    }

    if (kin >= 2) st.bossDmgMult *= (1.0f + 0.25f * st.synergyBoostMult);
    if (vlt >= 2) st.comboWindowMult *= (1.0f + 0.54f * st.synergyBoostMult);
    if (grd >= 2) st.bossDmgMult *= (1.0f + std::min(0.80f, 0.01f * static_cast<float>(run.coins / 5)) * st.synergyBoostMult);

    const int extraBalls = std::max(0, world.inPlayfieldBallCount() - 1);
    bool forceOneHull = false;

    for (int i = 0; i < run.relicCount; ++i) {
        const auto* d = data::findItemById(run.relicIds[i]);
        if (!d) continue;
        const float mk2 = (slot && isRelicUpgraded(*slot, i)) ? 1.50f : 1.0f;
        switch (d->op) {
            case data::EffectOp::LeadCoreHeavy:      st.bossDmgMult *= (1.0f + (d->valueB - 1.0f) * mk2); break;
            case data::EffectOp::GlassFlippersCrit:  st.flipperPowerScale *= d->valueA; if (mk2 > 1.1f) st.critChance01 += 0.15f; break;
            case data::EffectOp::DebtCollectorTax:   st.bossDmgMult *= (1.0f + std::min(1.80f, 0.25f * mk2 * static_cast<float>(run.coins / 50))); break;
            case data::EffectOp::LastStandDmg:       if (run.prepBallsLeft <= 1) st.bossDmgMult *= (1.0f + (d->valueA - 1.0f) * mk2); break;
            case data::EffectOp::StatBossDmgPct:     st.bossDmgMult *= (1.0f + d->valueA * 0.01f * mk2); break;
            case data::EffectOp::StatCritChancePct:
                st.critChance01 += d->valueA * 0.01f * mk2;
                if (d->valueB > st.critMult) st.critMult = d->valueB;
                if (d->id == 154) st.coinMult *= (1.0f + 0.15f * mk2);
                break;
            case data::EffectOp::StatChargeRatePct:
                st.chargeRateMult *= (1.0f + d->valueA * 0.01f * mk2);
                st.cardPowerMult *= (1.0f + d->valueA * 0.008f * mk2);
                st.cardEchoChance01 += d->valueA * 0.005f * mk2;
                break;
            case data::EffectOp::ProcShieldOrSave:
                if (d->id == 180 || d->id == 181) st.bonusKickbackLevels += (mk2 > 1.1f ? 2 : 1);
                break;
            case data::EffectOp::StatComboWindowPct: st.comboWindowMult *= (1.0f + d->valueA * 0.01f * mk2); break;
            case data::EffectOp::StatXpMultPct:      st.xpMult *= (1.0f + d->valueA * 0.01f * mk2); break;
            case data::EffectOp::StatCoinMultPct:
                st.coinMult *= (1.0f + d->valueA * 0.01f * mk2);
                if (d->valueB > 0.0f) st.shopDiscount01 += d->valueB * 0.01f * mk2;
                break;
            case data::EffectOp::StatDreadRatePct:
                if (d->trigger == data::TriggerKind::PassiveStat) {
                    st.dreadRateMult *= d->valueA;
                    if (d->id == 167) st.xpMult *= (1.0f + d->valueB * 0.01f * mk2);
                    else if (d->id == 173) st.bossDmgMult *= (1.0f + d->valueB * 0.01f * mk2);
                }
                break;
            case data::EffectOp::StatBallSpeedScale:
                st.ballSpeedScale *= d->valueA;
                if (d->id == 184) { st.gravityScale *= 0.88f; st.comboWindowMult *= (1.0f + 0.20f * mk2); }
                else if (d->valueB > 0.0f) st.bossDmgMult *= (1.0f + d->valueB * 0.01f * mk2);
                break;
            case data::EffectOp::StatFlipperPower:
                st.flipperPowerScale *= d->valueA;
                st.critChance01 += d->valueB * 0.01f * mk2;
                break;
            case data::EffectOp::StatExtraPrepOrHull:
                st.extraPrepBalls += static_cast<int>(d->valueA);
                st.maxHullHearts += static_cast<int>(d->valueB) + (mk2 > 1.1f ? 1 : 0);
                break;
            case data::EffectOp::StatShopDiscount:
                st.shopDiscount01 += d->valueA * 0.01f * mk2;
                if (d->valueB > 0.0f) st.coinMult *= (1.0f + d->valueB * 0.01f * mk2);
                break;
            case data::EffectOp::ScaleDmgPerCoin: {
                const float stacks = static_cast<float>(run.coins) / std::max(1.0f, d->valueB);
                if (d->id == 149) st.critChance01 += std::min(0.60f, stacks * d->valueA * 0.01f * mk2);
                else {
                    const float cap = ((d->id == 197) ? 1.60f : ((d->id == 162) ? 1.20f : 0.75f)) * mk2;
                    st.bossDmgMult *= (1.0f + std::min(cap, stacks * d->valueA * 0.01f * mk2));
                }
                break;
            }
            case data::EffectOp::ScaleDmgPerBall:
                st.bossDmgMult *= (1.0f + static_cast<float>(extraBalls) * d->valueA * 0.01f * mk2);
                break;
            case data::EffectOp::ScaleDmgPerCurse:
                st.bossDmgMult *= (1.0f + static_cast<float>(st.cursedCount) * d->valueA * 0.01f * mk2);
                break;
            case data::EffectOp::ScaleDmgPerDread: {
                const float thresh = (d->valueA > 1.0f) ? (d->valueA * 0.01f) : d->valueA;
                if (run.dread01 >= thresh) st.bossDmgMult *= (1.0f + d->valueB * 0.01f * mk2);
                break;
            }
            case data::EffectOp::ScaleDmgPerCombo:
                st.bossDmgMult *= (1.0f + static_cast<float>(std::min(40, world.comboCount())) * d->valueA * 0.01f * mk2);
                break;
            case data::EffectOp::ScaleDmgPerSocket:
                st.bossDmgMult *= (1.0f + static_cast<float>(st.mountedSocketCount) * d->valueA * 0.01f * mk2);
                break;
            case data::EffectOp::CurseTradeoff:
                st.bossDmgMult *= (1.0f + (d->valueA - 1.0f) * mk2);
                if (static_cast<int>(d->valueB) == 1) st.maxHullHearts -= 1;
                else if (static_cast<int>(d->valueB) == 2) st.gravityScale *= 1.18f;
                else if (static_cast<int>(d->valueB) == 3) forceOneHull = true;
                break;
            default: break;
        }
    }

    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        const auto pk = static_cast<data::TablePieceKind>(run.socketPieces[s]);
        if (pk == data::TablePieceKind::CursedIdol) { st.xpMult *= 2.0f; st.dreadRateMult *= 1.30f; }
        else if (pk == data::TablePieceKind::ChronoDial) { st.dreadRateMult *= 0.65f; st.cardPowerMult *= 1.20f; st.cardEchoChance01 += 0.15f; }
        else if (pk == data::TablePieceKind::ShieldCap) { st.bonusKickbackLevels += 1; }
        else if (pk == data::TablePieceKind::FrostCoil) { st.dreadRateMult *= 0.85f; }
        else if (pk == data::TablePieceKind::GoldAnvil) { st.critChance01 += 0.12f; }
    }

    if (bulletTimeTimer > 0.0f) {
        st.critChance01 = std::min(1.0f, st.critChance01 + 0.50f);
        st.critMult = std::max(st.critMult, 1.50f);
    }
    st.critChance01 = std::max(0.0f, std::min(0.95f, st.critChance01));
    st.shopDiscount01 = std::max(0.0f, std::min(0.55f, st.shopDiscount01));
    st.dreadRateMult = std::max(0.25f, std::min(3.0f, st.dreadRateMult));
    st.cardPowerMult = std::max(1.0f, std::min(3.0f, st.cardPowerMult));
    st.cardEchoChance01 = std::max(0.0f, std::min(0.80f, st.cardEchoChance01));
    st.maxHullHearts = forceOneHull ? 1 : std::max(1, std::min(6, st.maxHullHearts));
    return st;
}

}
