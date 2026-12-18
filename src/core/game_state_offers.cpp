#include "core/game_state.h"

#include <algorithm>
#include <cmath>

namespace core {

bool GameState::isItemPoolUnlocked(int catalogIdx) const {
    if (catalogIdx < 0 || catalogIdx >= data::kItemCatalogCount) return false;
    const auto& item = data::kItemCatalog[catalogIdx];
    if (item.metaTokenCost <= 0) return true;
    if (!slot_ || catalogIdx >= 32) return false;
    return (slot_->unlockedItemsMask & (1u << catalogIdx)) != 0u;
}

void GameState::rollOffers(bool isShop, bool isStarter, Rng& rng) {
    const ActiveRunSave& r = run();
    int pool[data::kItemCatalogCount]{};
    int poolCount = 0;

    for (int i = 0; i < data::kItemCatalogCount; ++i) {
        const auto& def = data::kItemCatalog[i];
        if (!isItemPoolUnlocked(i)) continue;
        if (isStarter && (def.id == 1 || def.kind == data::ItemKind::CursedRelic)) continue;
        if (def.kind == data::ItemKind::ActiveCard) {
            bool owned = false;
            for (int c = 0; c < r.handCardCount; ++c) {
                if (r.handCardIds[c] == def.id) { owned = true; break; }
            }
            if (owned || r.handCardCount >= data::kMaxHandCards) continue;
        }
        pool[poolCount++] = i;
    }

    for (int i = 0; i < 3; ++i) offers_[i] = {};
    if (poolCount == 0) return;

    for (int i = poolCount - 1; i > 0; --i) {
        const int j = rng.rangeInt(0, i);
        std::swap(pool[i], pool[j]);
    }

    if (isShop) {
        bool hasEmptySocket = false;
        for (int s = 0; s < cfg::kMaxSockets; ++s) {
            if (r.socketPieces[s] == 0) { hasEmptySocket = true; break; }
        }
        if (hasEmptySocket) {
            for (int k = 0; k < poolCount; ++k) {
                if (data::kItemCatalog[pool[k]].kind == data::ItemKind::TablePiece) {
                    std::swap(pool[0], pool[k]);
                    break;
                }
            }
        }
    }

    const int n = std::min(3, poolCount);
    const float floorScale = 1.0f + 0.35f * static_cast<float>(std::max<int>(0, static_cast<int>(r.floorNum) - 1));
    for (int i = 0; i < n; ++i) {
        const auto& def = data::kItemCatalog[pool[i]];
        offers_[i].itemId = def.id;
        offers_[i].cost = isStarter ? 0
            : (isShop ? def.coinCost : static_cast<int>(std::lround(static_cast<float>(def.xpCost) * floorScale)));
        offers_[i].sold = false;
    }
}

void GameState::rollRouletteOptions(Rng& rng) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const int count = data::kFloorMutatorCount;
    const int a = rng.rangeInt(0, count - 1);
    int b = rng.rangeInt(0, count - 2);
    if (b >= a) ++b;
    r.nextOptionA = static_cast<uint8_t>(a);
    r.nextOptionB = static_cast<uint8_t>(b);
}

bool GameState::grantItem(uint16_t itemId) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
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
        handCharge01_[idx] = 0.0f;
        return true;
    }

    if (def->kind == data::ItemKind::TablePiece) {
        int slotIdx = 0;
        bool placed = false;
        for (int s = 0; s < cfg::kMaxSockets; ++s) {
            if (r.socketPieces[s] == 0) { slotIdx = s; placed = true; break; }
        }
        if (!placed) slotIdx = static_cast<int>(r.floorNum + r.relicCount) % cfg::kMaxSockets;
        r.socketPieces[slotIdx] = static_cast<uint8_t>(def->pieceKind);
        r.socketDurations[slotIdx] = static_cast<uint8_t>(def->duration);
        socketFlash_[slotIdx] = 0.45f;
        return true;
    }

    if (r.relicCount >= data::kMaxRunRelics) return false;
    const int idx = r.relicCount++;
    r.relicIds[idx] = itemId;
    r.relicDurations[idx] = static_cast<uint8_t>(def->duration);
    return true;
}

void GameState::grantCardShardReward(EventBus& bus, Rng& rng) {
    if (cardShards_ < 3) return;
    cardShards_ -= 3;
    const ActiveRunSave& r = run();
    for (int i = 0; i < data::kItemCatalogCount; ++i) {
        const auto& def = data::kItemCatalog[i];
        if (!isItemPoolUnlocked(i)) continue;
        if (def.kind == data::ItemKind::ActiveCard && r.handCardCount < data::kMaxHandCards) {
            bool owned = false;
            for (int c = 0; c < r.handCardCount; ++c) if (r.handCardIds[c] == def.id) owned = true;
            if (!owned && grantItem(def.id)) {
                setStatus("3 SHARDS: %s!", def.name);
                bus.push({EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 1});
                return;
            }
        }
    }
    static constexpr uint16_t kRelics[5] = {30, 31, 32, 33, 34};
    grantItem(kRelics[rng.rangeInt(0, 4)]);
    setStatus("3 SHARDS: BONUS RELIC!");
    bus.push({EventType::CardCast, 119.0f, 150.0f, 1.2f, 0, 1});
}

void GameState::tickDurations(data::ItemDuration target) {
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    const uint8_t t = static_cast<uint8_t>(target);

    int writeCard = 0;
    for (int i = 0; i < r.handCardCount; ++i) {
        if (r.handCardDurations[i] == t) continue;
        r.handCardIds[writeCard] = r.handCardIds[i];
        r.handCardDurations[writeCard] = r.handCardDurations[i];
        handCharge01_[writeCard] = handCharge01_[i];
        ++writeCard;
    }
    for (int i = writeCard; i < data::kMaxHandCards; ++i) {
        r.handCardIds[i] = 0; r.handCardDurations[i] = 0; handCharge01_[i] = 0.0f;
    }
    r.handCardCount = writeCard;

    int writeRelic = 0;
    for (int i = 0; i < r.relicCount; ++i) {
        if (r.relicDurations[i] == t) continue;
        r.relicIds[writeRelic] = r.relicIds[i];
        r.relicDurations[writeRelic] = r.relicDurations[i];
        ++writeRelic;
    }
    for (int i = writeRelic; i < data::kMaxRunRelics; ++i) {
        r.relicIds[i] = 0; r.relicDurations[i] = 0;
    }
    r.relicCount = writeRelic;

    for (int s = 0; s < cfg::kMaxSockets; ++s) {
        if (r.socketPieces[s] != 0 && r.socketDurations[s] == t) {
            r.socketPieces[s] = 0;
            r.socketDurations[s] = 0;
        }
    }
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
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    r.dread01 = 0.0f;
    r.prepBallsLeft = 3;
    prepareFloorLaunch(world, static_cast<data::FloorMutatorId>(r.currentMutatorId));
    setStatus("FLOOR 1: HOLD A TO LAUNCH");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    (void)rng;
    persistCheckpoint();
    return true;
}

bool GameState::buyDraftOption(int offerIdx, PinballWorld& world, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::LevelUpDraft || pendingSocket_.active || offerIdx < 0 || offerIdx >= 3) return false;
    OfferSlot& off = offers_[offerIdx];
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    if (off.sold || off.itemId == 0 || r.xp < off.cost) return false;
    const auto* def = data::findItemById(off.itemId);
    if (!def) return false;
    if (def->kind == data::ItemKind::TablePiece) {
        r.xp -= off.cost;
        off.sold = true;
        pendingSocket_ = {true, off.itemId, offerIdx, off.cost, false, RunPhase::LevelUpDraft, true};
        setStatus("TAP A SOCKET FOR %s", def->name);
        bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return true;
    }
    if (!grantItem(off.itemId)) return false;
    r.xp -= off.cost;
    off.sold = true;
    bus.push({EventType::CardCast, 119.0f, 200.0f, 1.0f, 0, 0});
    finishDraftAndLaunch(world, bus, rng);
    setStatus("GOT %s! BALLS LEFT: %d", def->name, static_cast<int>(r.prepBallsLeft));
    return true;
}

bool GameState::rerollDraftOffers(EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::LevelUpDraft || pendingSocket_.active) return false;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    if (r.coins < 15) {
        setStatus("NEED 15C TO REROLL!");
        return false;
    }
    r.coins -= 15;
    rollOffers(false, false, rng);
    setStatus("DRAFT REROLLED! (-15C)");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    persistCheckpoint();
    return true;
}

void GameState::finishDraftAndLaunch(PinballWorld& world, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::LevelUpDraft) return;
    pendingSocket_ = {};
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    if (world.activeBallCount() == 0) {
        world.spawnBallInShooter(primaryBallType());
        twinCompanionSpawned_ = false;
    }
    setStatus("BALLS LEFT: %d", r.prepBallsLeft);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    (void)rng;
    persistCheckpoint();
}

bool GameState::buyShopOption(int offerIdx, EventBus& bus) {
    if (phase() != RunPhase::BetweenShop || pendingSocket_.active || offerIdx < 0 || offerIdx >= 3) return false;
    OfferSlot& off = offers_[offerIdx];
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    if (off.sold || off.itemId == 0 || r.coins < off.cost) return false;
    const auto* def = data::findItemById(off.itemId);
    if (!def) return false;
    if (def->kind == data::ItemKind::TablePiece) {
        r.coins -= off.cost;
        off.sold = true;
        pendingSocket_ = {true, off.itemId, offerIdx, off.cost, true, RunPhase::BetweenShop, false};
        setStatus("TAP A SOCKET FOR %s", def->name);
        bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        return true;
    }
    if (!grantItem(off.itemId)) return false;
    r.coins -= off.cost;
    off.sold = true;
    setStatus("BOUGHT %s!", def->name);
    bus.push({EventType::CardCast, 119.0f, 200.0f, 1.0f, 0, 2});
    return true;
}

bool GameState::placePendingSocketPiece(int socketIdx, PinballWorld& world, EventBus& bus, Rng& rng) {
    if (!pendingSocket_.active || socketIdx < 0 || socketIdx >= cfg::kMaxSockets) return false;
    const data::ItemDef* def = data::findItemById(pendingSocket_.itemId);
    if (!def || def->kind != data::ItemKind::TablePiece) return false;

    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r.socketPieces[socketIdx] = static_cast<uint8_t>(def->pieceKind);
    r.socketDurations[socketIdx] = static_cast<uint8_t>(def->duration);
    socketFlash_[socketIdx] = 0.60f;
    const auto& sock = world.table().sockets[socketIdx];
    bus.push({EventType::CardCast, sock.x, sock.y, 1.15f, socketIdx, 3});

    const PendingSocketPlacement done = pendingSocket_;
    pendingSocket_ = {};
    if (done.returnPhase == RunPhase::StarterPick) {
        r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
        r.dread01 = 0.0f;
        r.prepBallsLeft = 3;
        prepareFloorLaunch(world, static_cast<data::FloorMutatorId>(r.currentMutatorId));
        setStatus("BOLTED %s S%d! LAUNCH!", def->cardTag, socketIdx + 1);
        persistCheckpoint();
    } else if (done.launchAfterPlace) {
        finishDraftAndLaunch(world, bus, rng);
        setStatus("BOLTED %s S%d! BALL %d", def->cardTag, socketIdx + 1, static_cast<int>(r.prepBallsLeft));
    } else {
        setStatus("BOLTED %s TO S%d!", def->cardTag, socketIdx + 1);
        persistCheckpoint();
    }
    return true;
}

void GameState::cancelPendingSocketPiece(EventBus& bus) {
    if (!pendingSocket_.active) return;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    if (pendingSocket_.paidCost > 0) {
        if (pendingSocket_.paidInCoins) r.coins += pendingSocket_.paidCost;
        else r.xp += pendingSocket_.paidCost;
    }
    if (pendingSocket_.offerIdx >= 0 && pendingSocket_.offerIdx < 3) {
        offers_[pendingSocket_.offerIdx].sold = false;
    }
    pendingSocket_ = {};
    setStatus("CANCELED! COST REFUNDED");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
}

bool GameState::buyShopBonusUpgrade(EventBus& bus) {
    if (phase() != RunPhase::BetweenShop) return false;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    if (r.coins < 25) return false;
    r.coins -= 25;
    r.baseDamageBonus += 6;
    setStatus("+6 BASE DMG! (NOW +%d)", r.baseDamageBonus);
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    return true;
}

void GameState::enterBoardRoulette(EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::BetweenShop) return;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    rollRouletteOptions(rng);
    r.phase = static_cast<uint8_t>(RunPhase::BoardRoulette);
    setStatus("PICK BOARD (5L) OR SPIN!");
    bus.push({EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
    persistCheckpoint();
}

bool GameState::pickRouletteOption(int optIdx, PinballWorld& world, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::BoardRoulette || !slot_ || slot_->legendaryTokens < 5) return false;
    slot_->legendaryTokens -= 5;
    ActiveRunSave& r = slot_->run;
    r.currentMutatorId = (optIdx == 0) ? r.nextOptionA : r.nextOptionB;
    r.floorNum += 1;
    r.prepBallsLeft = 3;
    r.bossHullHearts = 3;
    r.dread01 = 0.0f;
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    prepareFloorLaunch(world, static_cast<data::FloorMutatorId>(r.currentMutatorId));
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    setStatus("FLR %d: %s", r.floorNum, mut.name);
    bus.push({EventType::CardCast, 119.0f, 180.0f, 1.1f, 0, 0});
    (void)rng;
    persistCheckpoint();
    return true;
}

void GameState::spinFreeRoulette(PinballWorld& world, EventBus& bus, Rng& rng) {
    if (phase() != RunPhase::BoardRoulette) return;
    ActiveRunSave& r = slot_ ? slot_->run : fallbackRun_;
    r.currentMutatorId = rng.chance(0.5f) ? r.nextOptionA : r.nextOptionB;
    r.floorNum += 1;
    r.prepBallsLeft = 3;
    r.bossHullHearts = 3;
    r.dread01 = 0.0f;
    r.phase = static_cast<uint8_t>(RunPhase::PrepBalls);
    prepareFloorLaunch(world, static_cast<data::FloorMutatorId>(r.currentMutatorId));
    const auto& mut = data::getFloorMutatorDef(static_cast<data::FloorMutatorId>(r.currentMutatorId));
    setStatus("SPUN FLR %d: %s", r.floorNum, mut.name);
    bus.push({EventType::CardCast, 119.0f, 180.0f, 1.1f, 0, 1});
    persistCheckpoint();
}

} // namespace core
