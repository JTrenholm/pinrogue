#include "core/game_state.h"

#include <algorithm>
#include <cmath>

namespace core {

bool GameState::isItemPoolUnlocked(int catalogIdx) const {
    if (catalogIdx < 0 || catalogIdx >= data::kItemCatalogCount) return false;
    if (isDailyMode() || isSeededMode()) {
        return isHardMode() || isInfiniteMode() || !data::kItemCatalog[catalogIdx].hardOnly;
    }
    return isItemEligibleForRun(slot_, data::kItemCatalog[catalogIdx], isHardMode() || isInfiniteMode());
}

int GameState::shopRerollCost() const {
    const int rr = std::max(0, static_cast<int>(run().shopRerollsThisFloor));
    if (rr == 0) return 20;
    if (rr == 1) return 30;
    return 45;
}

int GameState::shopKickbackLevel() const {
    return static_cast<int>((run().modeFlags >> 4) & 0x3u);
}

int GameState::shopKickbackCost() const {
    const int lv = shopKickbackLevel();
    return (lv == 0) ? 45 : ((lv == 1) ? 75 : 0);
}

bool GameState::canBuyShopKickback() const {
    return shopKickbackLevel() < 2;
}

bool GameState::canBuyShopMk2() const {
    const ActiveRunSave& r = run();
    for (int i = 0; i < r.handCardCount; ++i) {
        if ((r.handCardUpgradedMask & (1u << i)) == 0u) return true;
    }
    return false;
}

const char* GameState::shopMerchantTitle() const {
    switch (shopMerchant_) {
        case ShopMerchantKind::SoloFlipPieces: return "FLIP'S PIECE STASH";
        case ShopMerchantKind::SoloFlopRelics: return "FLOP'S RELIC ROOM";
        case ShopMerchantKind::DevilCursed:    return "DIABALLO'S CURSED";
        default:                               return "FLIP & FLOP SHOP";
    }
}

const char* GameState::shopMerchantBanter() const {
    static constexpr const char* kDual[6] = {
        "FLIP: BUY IT BEFORE FLOP DROPS IT.",
        "FLOP: NO REFUNDS ON DRAINED BALLS.",
        "FLIP: I PRICED THESE. FLOP JUST NODS.",
        "FLOP: LEFT SIDE SHINY, RIGHT SIDE STRONG.",
        "FLIP: STOP TILTING THE COUNTER.",
        "FLOP: YOU BREAK IT, YOU BOLT IT ON."
    };
    static constexpr const char* kFlip[4] = {
        "FLOP IS OUT BACK. PIECES ONLY.",
        "FRESH BOARD HARDWARE. CASH UP FRONT.",
        "BOLT IT DOWN BEFORE HE GETS BACK.",
        "NO RELICS TODAY. JUST HEAVY METAL."
    };
    static constexpr const char* kFlop[4] = {
        "FLIP LOST THE WRENCH. RELICS ONLY.",
        "QUIET. MY PRIVATE RELIC SHELF.",
        "HALF THE WEIGHT, TWICE THE PAYOUT.",
        "DONT ASK WHERE I FOUND THESE."
    };
    static constexpr const char* kDevil[4] = {
        "CHEAP POWER. STEEP FINE PRINT.",
        "TWENTY PERCENT OFF. ZERO GUARANTEES.",
        "THE HOUSE ALWAYS COLLECTS EVENTUALLY.",
        "SIGN HERE. WORRY ABOUT DREAD LATER."
    };
    switch (shopMerchant_) {
        case ShopMerchantKind::SoloFlipPieces: return kFlip[shopBanterIdx_ % 4];
        case ShopMerchantKind::SoloFlopRelics: return kFlop[shopBanterIdx_ % 4];
        case ShopMerchantKind::DevilCursed:    return kDevil[shopBanterIdx_ % 4];
        default:                               return kDual[shopBanterIdx_ % 6];
    }
}

void GameState::rollShopMerchant(Rng& rng) {
    const int roll = rng.rangeInt(0, 99);
    if (roll < 6)       shopMerchant_ = ShopMerchantKind::DevilCursed;
    else if (roll < 19) shopMerchant_ = ShopMerchantKind::SoloFlipPieces;
    else if (roll < 32) shopMerchant_ = ShopMerchantKind::SoloFlopRelics;
    else                shopMerchant_ = ShopMerchantKind::FlipAndFlop;
    shopBanterIdx_ = static_cast<uint8_t>(rng.rangeInt(0, 11));
}

void GameState::rollOffers(bool isShop, bool isStarter, Rng& rng) {
    const ActiveRunSave& r = run();
    int pool[data::kItemCatalogCount]{};
    int poolCount = 0;

    auto collectPool = [&](bool applyMerchantFilter) {
        poolCount = 0;
        for (int i = 0; i < data::kItemCatalogCount; ++i) {
            const auto& def = data::kItemCatalog[i];
            const bool isCursed = (def.kind == data::ItemKind::CursedRelic || def.rarity == data::ItemRarity::Cursed);
            if (applyMerchantFilter && isShop && shopMerchant_ == ShopMerchantKind::DevilCursed) {
                if (!isCursed) continue;
                if (def.hardOnly && !isItemPoolUnlocked(i)) continue;
            } else {
                if (!isItemPoolUnlocked(i)) continue;
                if (applyMerchantFilter && isShop) {
                    if (shopMerchant_ == ShopMerchantKind::SoloFlipPieces && def.kind != data::ItemKind::TablePiece) continue;
                    if (shopMerchant_ == ShopMerchantKind::SoloFlopRelics &&
                        def.kind != data::ItemKind::PassiveRelic && def.kind != data::ItemKind::Helper) continue;
                }
            }
            if (isStarter && isCursed) continue;
            if (def.kind == data::ItemKind::ActiveCard) {
                bool owned = false;
                for (int c = 0; c < r.handCardCount; ++c) {
                    if (r.handCardIds[c] == def.id) { owned = true; break; }
                }
                if (owned || r.handCardCount >= data::kMaxHandCards) continue;
            } else if (!isStarter && def.kind != data::ItemKind::TablePiece) {
                bool owned = false;
                for (int rl = 0; rl < r.relicCount; ++rl) {
                    if (r.relicIds[rl] == def.id) { owned = true; break; }
                }
                if (owned) continue;
            }
            pool[poolCount++] = i;
        }
    };

    collectPool(true);
    if (poolCount < 2 && isShop) collectPool(false);

    for (int i = 0; i < kMaxOfferSlots; ++i) offers_[i] = {};
    if (poolCount == 0) return;

    for (int i = poolCount - 1; i > 0; --i) {
        const int j = rng.rangeInt(0, i);
        std::swap(pool[i], pool[j]);
    }

    if (isStarter) {
        bool hasCard = false;
        const int chk = std::min(3, poolCount);
        for (int k = 0; k < chk; ++k) {
            if (data::kItemCatalog[pool[k]].kind == data::ItemKind::ActiveCard) { hasCard = true; break; }
        }
        if (!hasCard) {
            for (int k = chk; k < poolCount; ++k) {
                if (data::kItemCatalog[pool[k]].kind == data::ItemKind::ActiveCard) {
                    std::swap(pool[0], pool[k]); break;
                }
            }
        }
    } else if (isShop) {
        bool hasEmptySocket = false;
        for (int s = 0; s < cfg::kMaxSockets; ++s) {
            if (r.socketPieces[s] == 0) { hasEmptySocket = true; break; }
        }
        if (hasEmptySocket) {
            for (int k = 0; k < poolCount; ++k) {
                if (data::kItemCatalog[pool[k]].kind == data::ItemKind::TablePiece) {
                    std::swap(pool[0], pool[k]); break;
                }
            }
        }
    }

    const int n = std::min(isShop ? 4 : 3, poolCount);
    const int fOff = std::max<int>(0, static_cast<int>(r.floorNum) - 1);
    const int actIdx = fOff / 4;
    const float draftScale = 1.25f + 0.35f * static_cast<float>(fOff);
    float shopDisc = 0.0f;
    for (int rl = 0; rl < r.relicCount; ++rl) {
        if (const auto* rd = data::findItemById(r.relicIds[rl])) {
            if (rd->op == data::EffectOp::StatShopDiscount) shopDisc += rd->valueA * 0.01f;
            else if (rd->op == data::EffectOp::StatCoinMultPct && rd->valueB > 0.0f) shopDisc += rd->valueB * 0.01f;
        }
    }
    shopDisc = std::min(0.55f, shopDisc);
    const float devilDisc = (isShop && shopMerchant_ == ShopMerchantKind::DevilCursed) ? 0.80f : 1.0f;
    const float shopScale = (1.00f + 0.25f * static_cast<float>(actIdx)) * (1.0f - shopDisc) * devilDisc;

    for (int i = 0; i < n; ++i) {
        const auto& def = data::kItemCatalog[pool[i]];
        offers_[i].itemId = def.id;
        if (isStarter || (isShop && i == 0 && freeShopPickAvailable_)) {
            offers_[i].cost = 0;
        } else if (isShop) {
            const int rawC = static_cast<int>(std::lround((static_cast<float>(def.coinCost) * shopScale) / 5.0f)) * 5;
            offers_[i].cost = std::max(15, rawC);
        } else {
            const int rawX = static_cast<int>(std::lround((static_cast<float>(def.xpCost) * draftScale) / 5.0f)) * 5;
            offers_[i].cost = std::max(35, rawX);
        }
        offers_[i].sold = false;
    }
}

bool GameState::grantItem(uint16_t itemId) {
    ActiveRunSave& r = mutRun();
    const data::ItemDef* def = data::findItemById(itemId);
    if (!def) return false;

    if (def->kind == data::ItemKind::ActiveCard) {
        for (int i = 0; i < r.handCardCount; ++i) {
            if (r.handCardIds[i] == itemId) return false;
        }
        if (r.handCardCount >= data::kMaxHandCards) return false;
        const int idx = r.handCardCount++;
        r.handCardIds[idx] = itemId;
        r.handCardDurations[idx] = static_cast<uint8_t>(def->duration);
        handCharge01_[idx] = 1.0f;
    } else if (def->kind == data::ItemKind::TablePiece) {
        int slotIdx = 0;
        bool placed = false;
        for (int s = 0; s < cfg::kMaxSockets; ++s) {
            if (r.socketPieces[s] == 0) { slotIdx = s; placed = true; break; }
        }
        if (!placed) slotIdx = static_cast<int>(r.floorNum + r.relicCount) % cfg::kMaxSockets;
        r.socketPieces[slotIdx] = static_cast<uint8_t>(def->pieceKind);
        r.socketDurations[slotIdx] = static_cast<uint8_t>(def->duration);
        socketFlash_[slotIdx] = 0.45f;
    } else {
        if (r.relicCount >= data::kMaxRunRelics) return false;
        const int idx = r.relicCount++;
        r.relicIds[idx] = itemId;
        r.relicDurations[idx] = static_cast<uint8_t>(def->duration);
    }
    if (slot_ && !freePlayActive_ && !isItemEncountered(*slot_, itemId)) {
        markItemEncountered(*slot_, itemId);
        saveDirty_ = true;
    }
    const SynergyCounts syn = synergies();
    recordSynergiesDiscovered();
    if (syn.kinetic >= 4 || syn.swarm >= 4 || syn.volt >= 4 || syn.greed >= 4) r.runSynergyTier4Hit = 1;
    checkChallengesAndPersist();
    return true;
}

bool GameState::pickStarterOption(int offerIdx, PinballWorld& world, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::StarterPick || pendingSocket_.active || offerIdx < 0 || offerIdx >= 3) return false;
    if (offers_[offerIdx].itemId == 0) return false;
    const data::ItemDef* def = data::findItemById(offers_[offerIdx].itemId);
    if (def && def->kind == data::ItemKind::TablePiece) {
        pendingSocket_ = {true, offers_[offerIdx].itemId, offerIdx, 0, false, RunPhase::StarterPick, true};
        setStatus("TAP A SOCKET FOR %s", def->name);
        bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return true;
    }
    grantItem(offers_[offerIdx].itemId);
    ActiveRunSave& r = mutRun();
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    r.dread01 = 0.0f;
    r.prepBallsLeft = 3 + computeStats(world).extraPrepBalls;
    prepareFloorLaunch(world, static_cast<data::BiomeId>(r.currentBiomeId),
                       static_cast<data::FloorMutatorId>(r.currentMutatorId),
                       r.floorNum, r.activeFloorVariant);
    boardIntroActive_ = true;
    setStatus("FLOOR 1 OVERVIEW");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    (void)rng;
    snapshotLaunchCheckpoint();
    return true;
}

void GameState::enterPreBossDraftOrBattle(PinballWorld& world, BossSystem& boss,
                                          bool survivedTimer, EventBus& bus, Rng& rng) {
    ActiveRunSave& r = mutRun();
    if (survivedTimer) {
        carryoverExtraBalls_ = std::max(0, std::min(3, world.inPlayfieldBallCount() - 1));
        carryoverOverclock_ = overclockActive_;
        carryoverMagnetSec_ = magnetTimer_;
        carryoverVoltSec_ = voltTimer_;
        carryoverFloatSec_ = floatTimer_;
        if (isInBonusRoom()) exitBonusRoom(world, bus, false);
        else if (secretPortalOpen_) clearBonusRoomState();
    } else {
        carryoverExtraBalls_ = 0;
        carryoverOverclock_ = false;
        carryoverMagnetSec_ = carryoverVoltSec_ = carryoverFloatSec_ = 0.0f;
    }

    if (!survivedTimer && r.xp < 35) {
        enterBossBattle(world, boss, false, bus);
        return;
    }

    pendingBossAfterDraft_ = true;
    pendingBossEnraged_ = survivedTimer;
    world.clearBalls();
    r.phase = static_cast<uint8_t>(RunPhase::LevelUpDraft);
    rollOffers(false, false, rng);
    if (survivedTimer && carryoverExtraBalls_ > 0) {
        setStatus("SURVIVED! +%d BALL BANKED!", carryoverExtraBalls_);
    } else if (survivedTimer) {
        setStatus("PREP SURVIVED! PRE-BOSS DRAFT");
    } else {
        setStatus("PRE-BOSS XP DRAFT!");
    }
    bus.push({EventType::CardCast, 119.0f, 160.0f, 1.1f, 0, 5});
    snapshotLaunchCheckpoint();
}

bool GameState::buyDraftOption(int offerIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::LevelUpDraft || pendingSocket_.active || offerIdx < 0 || offerIdx >= 3) return false;
    OfferSlot& off = offers_[offerIdx];
    ActiveRunSave& r = mutRun();
    if (off.sold || off.itemId == 0 || r.xp < off.cost) return false;
    const auto* def = data::findItemById(off.itemId);
    if (!def) return false;
    if (def->kind == data::ItemKind::TablePiece) {
        r.xp -= off.cost; off.sold = true;
        pendingSocket_ = {true, off.itemId, offerIdx, off.cost, false, RunPhase::LevelUpDraft, false};
        setStatus("TAP A SOCKET FOR %s", def->name);
        bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return true;
    }
    if (!grantItem(off.itemId)) return false;
    r.xp -= off.cost; off.sold = true;
    bus.push({EventType::CardCast, 119.0f, 200.0f, 1.0f, 0, 0});
    bool anyLeft = false;
    for (int k = 0; k < 3; ++k) { if (!offers_[k].sold && offers_[k].itemId != 0) anyLeft = true; }
    if (!anyLeft) {
        const bool wasPreBoss = pendingBossAfterDraft_;
        finishDraftAndLaunch(world, boss, bus, rng);
        if (!wasPreBoss) setStatus("GOT %s! BALLS: %d", def->name, static_cast<int>(r.prepBallsLeft));
    } else {
        setStatus(pendingBossAfterDraft_ ? "GOT %s! BUY OR FIGHT BOSS" : "GOT %s! BUY MORE OR LAUNCH", def->cardTag);
        snapshotLaunchCheckpoint();
    }
    return true;
}

bool GameState::rerollDraftOffers(EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::LevelUpDraft || pendingSocket_.active) return false;
    ActiveRunSave& r = mutRun();
    if (r.coins < 15) { setStatus("NEED 15C TO REROLL!"); return false; }
    r.coins -= 15;
    rollOffers(false, false, rng);
    setStatus("DRAFT REROLLED! (-15C)");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    snapshotLaunchCheckpoint();
    return true;
}

void GameState::finishDraftAndLaunch(PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::LevelUpDraft) return;
    pendingSocket_ = {};
    if (pendingBossAfterDraft_) {
        const bool enr = pendingBossEnraged_;
        enterBossBattle(world, boss, enr, bus);
        return;
    }
    ActiveRunSave& r = mutRun();
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    if (world.activeBallCount() == 0) {
        world.spawnBallInShooter(primaryBallType());
        world.setKickbackArmed(true);
        twinCompanionSpawned_ = false;
    }
    setStatus("BALLS LEFT: %d", r.prepBallsLeft);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    (void)rng;
    snapshotLaunchCheckpoint();
}

bool GameState::buyShopOption(int offerIdx, EventBus& bus) {
    if (phase() != RunPhase::BetweenShop || pendingSocket_.active || offerIdx < 0 || offerIdx >= 4) return false;
    OfferSlot& off = offers_[offerIdx];
    ActiveRunSave& r = mutRun();
    if (off.sold || off.itemId == 0 || r.coins < off.cost) return false;
    const auto* def = data::findItemById(off.itemId);
    if (!def) return false;
    if (offerIdx == 0 && off.cost == 0 && freeShopPickAvailable_) freeShopPickAvailable_ = false;
    if (def->kind == data::ItemKind::TablePiece) {
        bool hadEmpty = false;
        for (int s = 0; s < cfg::kMaxSockets; ++s) { if (r.socketPieces[s] == 0) { hadEmpty = true; break; } }
        if (!grantItem(off.itemId)) return false;
        r.coins -= off.cost; off.sold = true;
        if (!hadEmpty) r.coins += 10;
        shopBanterIdx_ += 1;
        setStatus("STASHED %s! NEXT FLOOR", def->cardTag);
        bus.push({EventType::CardCast, 119.0f, 200.0f, 1.0f, 0, 3});
        snapshotLaunchCheckpoint();
        return true;
    }
    if (!grantItem(off.itemId)) return false;
    r.coins -= off.cost; off.sold = true;
    shopBanterIdx_ += 1;
    setStatus("BOUGHT %s!", def->name);
    bus.push({EventType::CardCast, 119.0f, 200.0f, 1.0f, 0, 2});
    snapshotLaunchCheckpoint();
    return true;
}

bool GameState::rerollShopOffers(EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::BetweenShop || pendingSocket_.active) return false;
    ActiveRunSave& r = mutRun();
    const int cost = shopRerollCost();
    if (r.coins < cost) { setStatus("NEED %dC TO REROLL!", cost); return false; }
    r.coins -= cost;
    r.shopRerollsThisFloor += 1;
    shopBanterIdx_ += 1;
    rollOffers(true, false, rng);
    setStatus("SHOP REROLLED! (-%dC)", cost);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    snapshotLaunchCheckpoint();
    return true;
}

bool GameState::buyShopHullPatch(EventBus& bus) {
    if (phase() != RunPhase::BetweenShop || pendingSocket_.active) return false;
    ActiveRunSave& r = mutRun();
    if (r.coins < 75) { setStatus("NEED 75C FOR HULL!"); return false; }
    r.coins -= 75;
    r.bossHullHearts = std::min<int32_t>(6, r.bossHullHearts + 1);
    setStatus("HULL PATCHED! (%d)", static_cast<int>(r.bossHullHearts));
    bus.push({EventType::CardCast, 119.0f, 200.0f, 1.0f, 0, 4});
    snapshotLaunchCheckpoint();
    return true;
}

bool GameState::buyShopKickbackUpgrade(EventBus& bus) {
    if (phase() != RunPhase::BetweenShop || pendingSocket_.active) return false;
    ActiveRunSave& r = mutRun();
    const int lv = shopKickbackLevel();
    if (lv >= 2) { setStatus("KICKBACK MAX LV3!"); return false; }
    const int cost = shopKickbackCost();
    if (r.coins < cost) { setStatus("NEED %dC FOR KICK LV%d!", cost, lv + 2); return false; }
    r.coins -= cost;
    const uint8_t nextLv = static_cast<uint8_t>(lv + 1);
    r.modeFlags = static_cast<uint8_t>((r.modeFlags & ~0x30u) | ((nextLv & 0x3u) << 4));
    setStatus("KICKBACK MAX LV%d!", static_cast<int>(nextLv) + 1);
    bus.push({EventType::CardCast, 119.0f, 200.0f, 1.15f, nextLv, 3});
    snapshotLaunchCheckpoint();
    return true;
}

bool GameState::buyShopMk2Upgrade(EventBus& bus) {
    if (phase() != RunPhase::BetweenShop || pendingSocket_.active) return false;
    ActiveRunSave& r = mutRun();
    if (!canBuyShopMk2()) { setStatus("ALL CARDS MK II!"); return false; }
    if (r.coins < 65) { setStatus("NEED 65C FOR MK II!"); return false; }
    for (int i = 0; i < r.handCardCount; ++i) {
        if ((r.handCardUpgradedMask & (1u << i)) == 0u) {
            r.coins -= 65;
            r.handCardUpgradedMask |= static_cast<uint8_t>(1u << i);
            const auto* d = data::findItemById(r.handCardIds[i]);
            setStatus("MK II: %s (+30%% ECHO)!", d ? d->cardTag : "CARD");
            bus.push({EventType::CardCast, 119.0f, 200.0f, 1.2f, i, 5});
            snapshotLaunchCheckpoint();
            return true;
        }
    }
    return false;
}

bool GameState::isItemSlotMk2(uint8_t kind, int slotIdx) const {
    const ActiveRunSave& r = run();
    if (kind == 0u) {
        return (slotIdx >= 0 && slotIdx < r.handCardCount) && ((r.handCardUpgradedMask & (1u << slotIdx)) != 0u);
    }
    if (kind == 1u) {
        if (slotIdx < 0 || slotIdx >= cfg::kMaxSockets) return false;
        return slot_ ? isSocketUpgraded(*slot_, slotIdx) : ((fallbackSocketUpMask_ & (1u << slotIdx)) != 0u);
    }
    if (kind == 2u) {
        if (slotIdx < 0 || slotIdx >= r.relicCount || slotIdx >= 16) return false;
        return slot_ ? isRelicUpgraded(*slot_, slotIdx) : ((fallbackRelicUpMask_ & (1u << slotIdx)) != 0u);
    }
    return false;
}

bool GameState::hasAnyUpgradeableItem() const {
    const ActiveRunSave& r = run();
    for (int i = 0; i < r.handCardCount; ++i) { if (!isItemSlotMk2(0u, i)) return true; }
    for (int s = 0; s < cfg::kMaxSockets; ++s) { if (r.socketPieces[s] != 0 && !isItemSlotMk2(1u, s)) return true; }
    for (int i = 0; i < r.relicCount && i < 16; ++i) { if (!isItemSlotMk2(2u, i)) return true; }
    return false;
}

bool GameState::forgeUpgradeItem(uint8_t kind, int slotIdx, EventBus& bus) {
    if (!forgeActive_) return false;
    ActiveRunSave& r = mutRun();
    if (isItemSlotMk2(kind, slotIdx)) { setStatus("ALREADY MK II!"); return false; }
    const int cost = forgeUpgradeCost(kind);
    if (r.coins < cost) { setStatus("NEED %dC TO FORGE!", cost); return false; }

    const char* tag = "ITEM";
    if (kind == 0u) {
        if (slotIdx < 0 || slotIdx >= r.handCardCount) return false;
        r.coins -= cost;
        r.handCardUpgradedMask |= static_cast<uint8_t>(1u << slotIdx);
        if (const auto* d = data::findItemById(r.handCardIds[slotIdx])) tag = d->cardTag;
    } else if (kind == 1u) {
        if (slotIdx < 0 || slotIdx >= cfg::kMaxSockets || r.socketPieces[slotIdx] == 0) return false;
        r.coins -= cost;
        if (slot_) setSocketUpgraded(*slot_, slotIdx, true);
        else fallbackSocketUpMask_ |= static_cast<uint8_t>(1u << slotIdx);
        if (const auto* d = data::findItemByPieceKind(static_cast<data::TablePieceKind>(r.socketPieces[slotIdx]))) tag = d->cardTag;
    } else if (kind == 2u) {
        if (slotIdx < 0 || slotIdx >= r.relicCount || slotIdx >= 16) return false;
        r.coins -= cost;
        if (slot_) setRelicUpgraded(*slot_, slotIdx, true);
        else fallbackRelicUpMask_ |= static_cast<uint16_t>(1u << slotIdx);
        if (const auto* d = data::findItemById(r.relicIds[slotIdx])) tag = d->cardTag;
    } else {
        return false;
    }
    setStatus("FORGED %s TO MK II!", tag);
    bus.push({EventType::CardCast, 119.0f, 180.0f, 1.2f, slotIdx, 5});
    snapshotLaunchCheckpoint();
    return true;
}

void GameState::finishForge(EventBus& bus) {
    if (!forgeActive_) return;
    forgeActive_ = false;
    setStatus(relocatingSockets_ ? "MOVE/DEL PIECES OR B:LAUNCH" : "HOLD A TO LAUNCH  L/R:FLIP");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    snapshotLaunchCheckpoint();
}

bool GameState::placePendingSocketPiece(int socketIdx, PinballWorld& world, BossSystem& boss, EventBus& bus, Rng& rng) {
    if (!pendingSocket_.active || socketIdx < 0 || socketIdx >= cfg::kMaxSockets) return false;
    const data::ItemDef* def = data::findItemById(pendingSocket_.itemId);
    if (!def || def->kind != data::ItemKind::TablePiece) return false;
    ActiveRunSave& r = mutRun();
    const bool replaced = (r.socketPieces[socketIdx] != 0);
    if (replaced) r.coins += 10;
    r.socketPieces[socketIdx] = static_cast<uint8_t>(def->pieceKind);
    r.socketDurations[socketIdx] = static_cast<uint8_t>(def->duration);
    if (slot_) setSocketUpgraded(*slot_, socketIdx, false);
    else fallbackSocketUpMask_ &= static_cast<uint8_t>(~(1u << socketIdx));
    socketFlash_[socketIdx] = 0.60f;
    const auto& sock = world.table().sockets[socketIdx];
    bus.push({EventType::CardCast, sock.x, sock.y, 1.15f, socketIdx, 3});
    const PendingSocketPlacement done = pendingSocket_;
    pendingSocket_ = {};
    recordSynergiesDiscovered();
    if (done.returnPhase == RunPhase::StarterPick) {
        r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
        r.dread01 = 0.0f; r.prepBallsLeft = 3 + computeStats(world).extraPrepBalls;
        prepareFloorLaunch(world, static_cast<data::BiomeId>(r.currentBiomeId),
                           static_cast<data::FloorMutatorId>(r.currentMutatorId), r.floorNum, r.activeFloorVariant);
        boardIntroActive_ = true;
        setStatus("FLOOR 1 OVERVIEW");
        snapshotLaunchCheckpoint();
    } else if (done.launchAfterPlace) {
        finishDraftAndLaunch(world, boss, bus, rng);
        if (replaced) setStatus("REPLACED S%d (+10C)!", socketIdx + 1);
        else setStatus("BOLTED %s S%d!", def->cardTag, socketIdx + 1);
    } else {
        if (replaced) setStatus("REPLACED S%d (+10C)!", socketIdx + 1);
        else setStatus("BOLTED %s S%d!", def->cardTag, socketIdx + 1);
        snapshotLaunchCheckpoint();
    }
    return true;
}

bool GameState::selectRelocateSocket(int socketIdx, PinballWorld& world, EventBus& bus) {
    if (!relocatingSockets_ || socketIdx < 0 || socketIdx >= cfg::kMaxSockets) return false;
    ActiveRunSave& r = mutRun();
    if (relocateFromSocket_ < 0) {
        if (r.socketPieces[socketIdx] == 0) {
            setStatus("SOCKET S%d EMPTY!", socketIdx + 1);
            return false;
        }
        relocateFromSocket_ = socketIdx;
        const auto* d = data::findItemByPieceKind(static_cast<data::TablePieceKind>(r.socketPieces[socketIdx]));
        setStatus("HOLD %s: TAP TARGET OR X:DEL", d ? d->cardTag : "PIECE");
        bus.push({EventType::UiClick, 0.0f, 0.0f, 0.9f, socketIdx, 0});
        return true;
    }
    if (relocateFromSocket_ == socketIdx) {
        relocateFromSocket_ = -1;
        setStatus("PICK PIECE TO MOVE OR B:DONE");
        bus.push({EventType::UiClick, 0.0f, 0.0f, 0.8f, socketIdx, 0});
        return true;
    }
    std::swap(r.socketPieces[relocateFromSocket_], r.socketPieces[socketIdx]);
    std::swap(r.socketDurations[relocateFromSocket_], r.socketDurations[socketIdx]);
    const bool mkA = isItemSlotMk2(1u, relocateFromSocket_);
    const bool mkB = isItemSlotMk2(1u, socketIdx);
    if (slot_) { setSocketUpgraded(*slot_, relocateFromSocket_, mkB); setSocketUpgraded(*slot_, socketIdx, mkA); }
    else {
        if (mkB) fallbackSocketUpMask_ |= static_cast<uint8_t>(1u << relocateFromSocket_);
        else fallbackSocketUpMask_ &= static_cast<uint8_t>(~(1u << relocateFromSocket_));
        if (mkA) fallbackSocketUpMask_ |= static_cast<uint8_t>(1u << socketIdx);
        else fallbackSocketUpMask_ &= static_cast<uint8_t>(~(1u << socketIdx));
    }
    socketFlash_[socketIdx] = 0.50f;
    const int safeIdx = (world.table().socketCount > 0)
        ? std::max(0, std::min(socketIdx, world.table().socketCount - 1)) : 0;
    const auto& sock = world.table().sockets[safeIdx];
    bus.push({EventType::CardCast, sock.x, sock.y, 1.0f, socketIdx, 3});
    relocateFromSocket_ = -1;
    setStatus("MOVED TO S%d! B: LAUNCH", socketIdx + 1);
    return true;
}

bool GameState::deleteRelocateSocket(int socketIdx, EventBus& bus) {
    if (!relocatingSockets_) return false;
    const int target = (relocateFromSocket_ >= 0) ? relocateFromSocket_ : socketIdx;
    if (target < 0 || target >= cfg::kMaxSockets) return false;
    ActiveRunSave& r = mutRun();
    if (r.socketPieces[target] == 0) return false;
    r.socketPieces[target] = 0;
    r.socketDurations[target] = 0;
    if (slot_) setSocketUpgraded(*slot_, target, false);
    else fallbackSocketUpMask_ &= static_cast<uint8_t>(~(1u << target));
    r.coins += 10;
    relocateFromSocket_ = -1;
    setStatus("SCRAPPED S%d (+10C)!", target + 1);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, target, 0});
    return true;
}

void GameState::finishRelocateSockets(EventBus& bus) {
    if (!relocatingSockets_) return;
    relocatingSockets_ = false;
    relocateFromSocket_ = -1;
    setStatus("PIECES LOCKED! HOLD A LAUNCH");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    snapshotLaunchCheckpoint();
}

void GameState::cancelPendingSocketPiece(EventBus& bus) {
    if (!pendingSocket_.active) return;
    ActiveRunSave& r = mutRun();
    if (pendingSocket_.paidCost > 0) {
        if (pendingSocket_.paidInCoins) r.coins += pendingSocket_.paidCost;
        else r.xp += pendingSocket_.paidCost;
    }
    if (pendingSocket_.offerIdx >= 0 && pendingSocket_.offerIdx < kMaxOfferSlots) {
        offers_[pendingSocket_.offerIdx].sold = false;
    }
    pendingSocket_ = {};
    setStatus("CANCELED! REFUNDED");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
}

bool GameState::buyShopBonusUpgrade(EventBus& bus) {
    if (phase() != RunPhase::BetweenShop) return false;
    ActiveRunSave& r = mutRun();
    const int cost = shopDmgCost();
    if (r.coins < cost) return false;
    r.coins -= cost; r.shopDmgBuys += 1; r.baseDamageBonus += 6;
    setStatus("+6 BASE DMG! (+%d)", r.baseDamageBonus);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    snapshotLaunchCheckpoint();
    return true;
}

}
