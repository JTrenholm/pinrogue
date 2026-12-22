#include "platform_3ds/deck_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "data/constants.h"

namespace plat {
namespace {

constexpr float kCanvBoxX = 8.0f, kCanvBoxY = 24.0f, kCanvBoxW = 132.0f, kCanvBoxH = 206.0f;
constexpr const char kNameKeys[37] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

struct CanvasMap { float ox = 0.0f, oy = 0.0f, s = 0.45f; int boardH = 380; };

CanvasMap makeCanvasMap(uint8_t heightMode) {
    CanvasMap m{};
    m.boardH = data::customBoardHeightPx(heightMode);
    m.s = std::min((kCanvBoxW - 6.0f) / 260.0f, (kCanvBoxH - 6.0f) / static_cast<float>(m.boardH));
    m.ox = kCanvBoxX + (kCanvBoxW - 260.0f * m.s) * 0.5f;
    m.oy = kCanvBoxY + (kCanvBoxH - static_cast<float>(m.boardH) * m.s) * 0.5f;
    return m;
}

struct RectBtn { int id; float x, y, w, h; };
constexpr RectBtn kToolBtns[19] = {
    { 0, 146.0f,  24.0f, 80.0f, 21.0f }, { 1, 230.0f,  24.0f, 80.0f, 21.0f },
    { 2, 146.0f,  48.0f, 80.0f, 21.0f }, { 3, 230.0f,  48.0f, 80.0f, 21.0f },
    { 4, 146.0f,  72.0f, 80.0f, 21.0f }, { 5, 230.0f,  72.0f, 80.0f, 21.0f },
    { 6, 146.0f,  96.0f, 80.0f, 21.0f }, { 7, 230.0f,  96.0f, 80.0f, 21.0f },
    { 8,  146.0f, 123.0f, 80.0f, 20.0f }, { 9,  230.0f, 123.0f, 80.0f, 20.0f },
    { 10, 146.0f, 146.0f, 52.0f, 20.0f }, { 11, 202.0f, 146.0f, 52.0f, 20.0f }, { 18, 258.0f, 146.0f, 52.0f, 20.0f },
    { 12, 146.0f, 173.0f, 52.0f, 26.0f }, { 13, 202.0f, 173.0f, 52.0f, 26.0f }, { 14, 258.0f, 173.0f, 52.0f, 26.0f },
    { 15, 146.0f, 204.0f, 52.0f, 26.0f }, { 16, 202.0f, 204.0f, 52.0f, 26.0f }, { 17, 258.0f, 204.0f, 52.0f, 26.0f }
};

const char* cyclePocketType(uint8_t& flags, uint8_t flagBit, uint8_t& kind) {
    static constexpr data::HoleKind kCycle[6] = {
        data::HoleKind::Shop, data::HoleKind::Multiball, data::HoleKind::Overcharge,
        data::HoleKind::Bounty, data::HoleKind::Warp, data::HoleKind::Secret
    };
    static constexpr const char* kNames[6] = {
        "LOOT", "LOCK", "BOOST", "BOUNTY", "WARP", "VAULT"
    };
    if ((flags & flagBit) == 0u) {
        flags |= flagBit;
        kind = static_cast<uint8_t>(kCycle[0]);
        return kNames[0];
    }
    int cur = -1;
    for (int i = 0; i < 6; ++i) {
        if (kind == static_cast<uint8_t>(kCycle[i])) { cur = i; break; }
    }
    if (cur < 0 || cur == 5) {
        flags &= static_cast<uint8_t>(~flagBit);
        return "OFF";
    }
    kind = static_cast<uint8_t>(kCycle[cur + 1]);
    return kNames[cur + 1];
}

void clampEditableCoord(uint8_t heightMode, float bx, float by, uint8_t& outX, uint8_t& outYHalf) {
    const int bh = data::customBoardHeightPx(heightMode);
    outX = static_cast<uint8_t>(std::max(24, std::min(214, static_cast<int>(std::lround(bx * 0.5f)) * 2)));
    outYHalf = static_cast<uint8_t>(std::max(64, std::min(bh - 122, static_cast<int>(std::lround(by * 0.5f)) * 2)) / 2);
}

bool eraseNearestPiece(data::CustomTableSpec& s, float bx, float by) {
    int bk = -1, bi = -1; float bestD = 20.0f;
    auto chk = [&](int k, int idx, float d) { if (d < bestD) { bestD = d; bk = k; bi = idx; } };
    for (int i = 0; i < s.bumperCount; ++i) chk(0, i, std::hypot(bx - s.bumpers[i].x, by - s.bumpers[i].yHalf * 2.0f));
    for (int i = 0; i < s.gearCount; ++i)   chk(1, i, std::hypot(bx - s.gears[i].x, by - s.gears[i].yHalf * 2.0f));
    for (int i = 0; i < s.moverCount; ++i) {
        const float d0 = std::hypot(bx - s.movers[i].x0, by - s.movers[i].y0Half * 2.0f);
        const float d1 = std::hypot(bx - s.movers[i].x1, by - s.movers[i].y1Half * 2.0f);
        const float dm = std::hypot(bx - 0.5f * (s.movers[i].x0 + s.movers[i].x1), by - static_cast<float>(s.movers[i].y0Half + s.movers[i].y1Half));
        chk(2, i, std::min(dm, std::min(d0, d1)));
    }
    for (int i = 0; i < s.dropCount; ++i)   chk(3, i, std::hypot(bx - s.drops[i].x, by - s.drops[i].yHalf * 2.0f));
    for (int i = 0; i < s.wallCount; ++i) {
        const float d0 = std::hypot(bx - s.walls[i].x0, by - s.walls[i].y0Half * 2.0f);
        const float d1 = std::hypot(bx - s.walls[i].x1, by - s.walls[i].y1Half * 2.0f);
        const float dm = std::hypot(bx - 0.5f * (s.walls[i].x0 + s.walls[i].x1), by - static_cast<float>(s.walls[i].y0Half + s.walls[i].y1Half));
        chk(4, i, std::min(dm, std::min(d0, d1)));
    }
    for (int i = 0; i < s.socketCount; ++i) chk(5, i, std::hypot(bx - s.sockets[i].x, by - s.sockets[i].yHalf * 2.0f));
    if ((s.flags & data::kCustomFlagWarpPair) != 0u)
        chk(6, 0, std::min(std::hypot(bx - s.warpAX, by - s.warpAYHalf * 2.0f), std::hypot(bx - s.warpBX, by - s.warpBYHalf * 2.0f)));
    if (bk < 0) return false;
    if (bk == 0) { for (int i = bi; i + 1 < s.bumperCount; ++i) s.bumpers[i] = s.bumpers[i + 1]; --s.bumperCount; }
    else if (bk == 1) { for (int i = bi; i + 1 < s.gearCount; ++i) s.gears[i] = s.gears[i + 1]; --s.gearCount; }
    else if (bk == 2) { for (int i = bi; i + 1 < s.moverCount; ++i) s.movers[i] = s.movers[i + 1]; --s.moverCount; }
    else if (bk == 3) { for (int i = bi; i + 1 < s.dropCount; ++i) s.drops[i] = s.drops[i + 1]; --s.dropCount; }
    else if (bk == 4) { for (int i = bi; i + 1 < s.wallCount; ++i) s.walls[i] = s.walls[i + 1]; --s.wallCount; }
    else if (bk == 5) { for (int i = bi; i + 1 < s.socketCount; ++i) s.sockets[i] = s.sockets[i + 1]; --s.socketCount; }
    else if (bk == 6) { s.flags &= static_cast<uint8_t>(~data::kCustomFlagWarpPair); }
    return true;
}

}

void DeckUi::syncBuilderWorld(core::PinballWorld& world) {
    const data::TableDef td = data::buildCustomTableDef(builderSpec_);
    builderVal_ = data::validateCustomTable(td);
    const cfg::TuningConfig saved = world.tuning();
    world.init(td, saved);
    world.setBossArenaActive(false);
    uint8_t bin[256]{};
    builderBinBytes_ = data::encodeCustomTableBinary(builderSpec_, bin, sizeof(bin));
    builderQrReady_ = (builderBinBytes_ > 0) && encodeQrBinary(bin, builderBinBytes_, builderQr_);
    builderBmpSaved_ = false;
}

void DeckUi::openTableBuilder(const data::CustomTableSpec& spec, const char* filePath,
                              int initialMode, core::PinballWorld& world) {
    builderSpec_ = spec;
    data::sanitizeCustomTableName(builderSpec_.name, builderSpec_.name);
    std::snprintf(builderFilePath_, sizeof(builderFilePath_), "%s", filePath ? filePath : "");
    builderMode_ = std::max(0, std::min(2, initialMode));
    builderTool_ = 0; builderHasAnchor_ = false; builderTestMode_ = false; builderMsg_[0] = '\0';
    clearTransientHud();
    visualResetPending_ = true;
    syncBuilderWorld(world);
    enterScreen(AppScreen::TableBuilder);
}

void DeckUi::returnToBuilderFromTest(core::GameState& state, core::PinballWorld& world,
                                     core::BossSystem& boss, core::EventBus& bus) {
    builderTestMode_ = false; state.exitFreePlay(); boss.reset(); builderMode_ = 0;
    clearTransientHud();
    visualResetPending_ = true;
    syncBuilderWorld(world);
    std::snprintf(builderMsg_, sizeof(builderMsg_), "BACK IN BUILDER");
    enterScreen(AppScreen::TableBuilder);
    bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
}

void DeckUi::updateTableBuilder(bool touchDown, int tx, int ty, float dtSec, u32 kDown,
                                core::GameState& state, core::PinballWorld& world,
                                core::BossSystem& boss, core::EventBus& bus, core::Rng& rng) {
    builderAnimSec_ += dtSec;
    if (builderMode_ == 1) {
        if (kDown & KEY_B) {
            data::sanitizeCustomTableName(builderSpec_.name, builderSpec_.name);
            builderMode_ = 0; syncBuilderWorld(world);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        }
        int hit = -1;
        if (touchDown) {
            for (int k = 0; k < 36; ++k) {
                const int kx = 8 + (k % 9) * 34, ky = 56 + (k / 9) * 26;
                if (tx >= kx && tx < kx + 31 && ty >= ky && ty < ky + 23) { hit = k; break; }
            }
        }
        if (touchDown) {
            if (builderNameKey_ < 0 && hit >= 0) builderNameKey_ = hit;
            else if (builderNameKey_ >= 0 && hit != builderNameKey_) builderNameKey_ = -1;
        } else if (builderNameKey_ >= 0) {
            const size_t l = std::strlen(builderSpec_.name);
            if (l < static_cast<size_t>(data::kMaxCustomNameLen)) {
                builderSpec_.name[l] = kNameKeys[builderNameKey_]; builderSpec_.name[l + 1] = '\0';
            }
            builderNameKey_ = -1; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        }
        menuBtns_[0].x = 14.0f; menuBtns_[0].y = 166.0f; menuBtns_[0].w = 68.0f; menuBtns_[0].h = 26.0f;
        menuBtns_[1].x = 88.0f; menuBtns_[1].y = 166.0f; menuBtns_[1].w = 68.0f; menuBtns_[1].h = 26.0f;
        menuBtns_[2].x = 162.0f; menuBtns_[2].y = 166.0f; menuBtns_[2].w = 68.0f; menuBtns_[2].h = 26.0f;
        primaryBtn_.x = 236.0f; primaryBtn_.y = 166.0f; primaryBtn_.w = 70.0f; primaryBtn_.h = 26.0f;
        if (menuBtns_[0].update(touchDown, tx, ty, dtSec)) {
            const size_t l = std::strlen(builderSpec_.name);
            if (l > 0 && l < static_cast<size_t>(data::kMaxCustomNameLen)) { builderSpec_.name[l] = ' '; builderSpec_.name[l + 1] = '\0'; }
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        } else if (menuBtns_[1].update(touchDown, tx, ty, dtSec)) {
            const size_t l = std::strlen(builderSpec_.name); if (l > 0) builderSpec_.name[l - 1] = '\0';
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        } else if (menuBtns_[2].update(touchDown, tx, ty, dtSec)) {
            builderSpec_.name[0] = '\0'; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 0, 0});
        } else if (primaryBtn_.update(touchDown, tx, ty, dtSec) || (kDown & KEY_A)) {
            data::sanitizeCustomTableName(builderSpec_.name, builderSpec_.name);
            builderMode_ = 0; syncBuilderWorld(world);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }
    if (builderMode_ == 2) {
        if (kDown & KEY_B) { builderMode_ = 0; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return; }
        menuBtns_[0].x = 176.0f; menuBtns_[0].y = 44.0f;  menuBtns_[0].w = 130.0f; menuBtns_[0].h = 30.0f;
        menuBtns_[1].x = 176.0f; menuBtns_[1].y = 80.0f;  menuBtns_[1].w = 130.0f; menuBtns_[1].h = 30.0f;
        menuBtns_[2].x = 176.0f; menuBtns_[2].y = 116.0f; menuBtns_[2].w = 130.0f; menuBtns_[2].h = 30.0f;
        primaryBtn_.x  = 176.0f; primaryBtn_.y  = 152.0f; primaryBtn_.w  = 130.0f; primaryBtn_.h  = 30.0f;
        backBtn_.x     = 176.0f; backBtn_.y     = 188.0f; backBtn_.w     = 130.0f; backBtn_.h     = 32.0f;
        if (menuBtns_[0].update(touchDown, tx, ty, dtSec)) {
            if (data::saveCustomTableFile(builderSpec_, builderFilePath_, sizeof(builderFilePath_))) {
                refreshCustomTablesList(); std::snprintf(builderMsg_, sizeof(builderMsg_), "SAVED .PNTBL TO SD!");
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, 0, 5});
            } else std::snprintf(builderMsg_, sizeof(builderMsg_), "SD SAVE FAILED");
        } else if (menuBtns_[1].update(touchDown, tx, ty, dtSec)) {
            if (builderQrReady_) {
                char bmpPath[96]{}, slug[16]{}; int n = 0;
                for (const char* p = builderSpec_.name; *p && n < 12; ++p) {
                    if ((*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')) slug[n++] = *p;
                    else if (*p == ' ') slug[n++] = '_';
                }
                if (n == 0) std::snprintf(slug, sizeof(slug), "TABLE"); else slug[n] = '\0';
                std::snprintf(bmpPath, sizeof(bmpPath), "sdmc:/3ds/pinrogue/exports/TBL_%s.bmp", slug);
                char qrSub[48]{};
                std::snprintf(qrSub, sizeof(qrSub), "%s - %s %dPX",
                              builderSpec_.name,
                              data::biomeShortName(static_cast<data::BiomeId>(builderSpec_.biomeId)),
                              data::customBoardHeightPx(builderSpec_.heightMode));
                builderBmpSaved_ = exportQrBmp(builderQr_, bmpPath, 4, 4, "PINROGUE BOARD", qrSub);
                std::snprintf(builderMsg_, sizeof(builderMsg_), builderBmpSaved_ ? "EXPORTED QR .BMP!" : "BMP EXPORT FAILED");
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, 0, static_cast<uint8_t>(builderBmpSaved_ ? 5u : 8u)});
            }
        } else if (menuBtns_[2].update(touchDown, tx, ty, dtSec) || (kDown & KEY_START)) {
            startCustomFreePlayFlow(builderSpec_, true, state, world, boss, rng);
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
        } else if (builderFilePath_[0] != '\0' && primaryBtn_.update(touchDown, tx, ty, dtSec)) {
            if (data::deleteCustomTableFile(builderFilePath_)) {
                builderFilePath_[0] = '\0'; refreshCustomTablesList(); freePlayTab_ = 1;
                enterScreen(AppScreen::FreePlay); bus.push({core::EventType::TiltTriggered, 0.0f, 0.0f, 0.9f, 0, 0}); return;
            }
        } else if (backBtn_.update(touchDown, tx, ty, dtSec)) {
            builderMode_ = 0; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0});
        }
        return;
    }

    if (kDown & KEY_START) {
        startCustomFreePlayFlow(builderSpec_, true, state, world, boss, rng);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
    }
    if (kDown & KEY_B) {
        if (builderHasAnchor_) {
            builderHasAnchor_ = false; std::snprintf(builderMsg_, sizeof(builderMsg_), "CANCELED POINT 1");
            bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.85f, 0, 0}); return;
        }
        freePlayTab_ = 1; enterScreen(AppScreen::FreePlay);
        bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 0, 0}); return;
    }

    const bool inCanvas = touchDown && tx >= static_cast<int>(kCanvBoxX) && tx < static_cast<int>(kCanvBoxX + kCanvBoxW) &&
                          ty >= static_cast<int>(kCanvBoxY) && ty < static_cast<int>(kCanvBoxY + kCanvBoxH);
    if (inCanvas && !builderCanvasHeld_) {
        builderCanvasHeld_ = true;
        const CanvasMap cm = makeCanvasMap(builderSpec_.heightMode);
        const float bx = (static_cast<float>(tx) - cm.ox) / cm.s, by = (static_cast<float>(ty) - cm.oy) / cm.s;
        uint8_t qx = 119, qyH = 80; clampEditableCoord(builderSpec_.heightMode, bx, by, qx, qyH);
        bool mod = false;
        if (builderTool_ == 0) {
            bool tog = false;
            for (int i = 0; i < builderSpec_.bumperCount; ++i)
                if (std::hypot(bx - builderSpec_.bumpers[i].x, by - builderSpec_.bumpers[i].yHalf * 2.0f) < 14.0f) {
                    builderSpec_.bumpers[i].isAmber ^= 1u; tog = mod = true; std::snprintf(builderMsg_, sizeof(builderMsg_), "FLIPPED BUMPER COLOR"); break;
                }
            if (!tog) {
                if (builderSpec_.bumperCount < data::kMaxCustomBumpers) {
                    const uint8_t idx = builderSpec_.bumperCount++;
                    builderSpec_.bumpers[idx] = { qx, qyH, static_cast<uint8_t>(idx & 1u) }; mod = true;
                    std::snprintf(builderMsg_, sizeof(builderMsg_), "PLACED BUMPER %d/5", static_cast<int>(builderSpec_.bumperCount));
                } else std::snprintf(builderMsg_, sizeof(builderMsg_), "MAX 5 BUMPERS");
            }
        } else if (builderTool_ == 1) {
            bool tog = false;
            for (int i = 0; i < builderSpec_.gearCount; ++i)
                if (std::hypot(bx - builderSpec_.gears[i].x, by - builderSpec_.gears[i].yHalf * 2.0f) < 14.0f) {
                    builderSpec_.gears[i].cw ^= 1u; tog = mod = true; std::snprintf(builderMsg_, sizeof(builderMsg_), "FLIPPED GEAR SPIN"); break;
                }
            if (!tog) {
                if (builderSpec_.gearCount < data::kMaxCustomGears) {
                    const uint8_t idx = builderSpec_.gearCount++;
                    builderSpec_.gears[idx] = { qx, qyH, static_cast<uint8_t>((idx & 1u) == 0u ? 1u : 0u) }; mod = true;
                    std::snprintf(builderMsg_, sizeof(builderMsg_), "PLACED GEAR %d/3", static_cast<int>(builderSpec_.gearCount));
                } else std::snprintf(builderMsg_, sizeof(builderMsg_), "MAX 3 GEARS");
            }
        } else if (builderTool_ == 2) {
            if (builderSpec_.moverCount >= data::kMaxCustomMovers) { std::snprintf(builderMsg_, sizeof(builderMsg_), "MAX 2 MOVERS"); builderHasAnchor_ = false; }
            else if (!builderHasAnchor_) { builderHasAnchor_ = true; builderAnchorX_ = qx; builderAnchorYHalf_ = qyH; std::snprintf(builderMsg_, sizeof(builderMsg_), "MOVER: TAP END POINT"); }
            else {
                if (std::hypot(static_cast<float>(qx - builderAnchorX_), static_cast<float>(qyH - builderAnchorYHalf_) * 2.0f) >= 14.0f) {
                    builderSpec_.movers[builderSpec_.moverCount++] = { builderAnchorX_, builderAnchorYHalf_, qx, qyH }; mod = true;
                    std::snprintf(builderMsg_, sizeof(builderMsg_), "PLACED MOVER %d/2", static_cast<int>(builderSpec_.moverCount));
                } else std::snprintf(builderMsg_, sizeof(builderMsg_), "TOO SHORT - RETRY");
                builderHasAnchor_ = false;
            }
        } else if (builderTool_ == 3) {
            bool tog = false;
            for (int i = 0; i < builderSpec_.dropCount; ++i)
                if (std::hypot(bx - builderSpec_.drops[i].x, by - builderSpec_.drops[i].yHalf * 2.0f) < 13.0f) {
                    builderSpec_.drops[i].orient = static_cast<uint8_t>((builderSpec_.drops[i].orient + 1u) % 3u);
                    tog = mod = true; std::snprintf(builderMsg_, sizeof(builderMsg_), "ROTATED DROP TARGET"); break;
                }
            if (!tog) {
                if (builderSpec_.dropCount < data::kMaxCustomDrops) {
                    builderSpec_.drops[builderSpec_.dropCount++] = { qx, qyH, static_cast<uint8_t>((qx < 119) ? 0u : 1u) }; mod = true;
                    std::snprintf(builderMsg_, sizeof(builderMsg_), "PLACED DROP %d/3", static_cast<int>(builderSpec_.dropCount));
                } else std::snprintf(builderMsg_, sizeof(builderMsg_), "MAX 3 DROPS");
            }
        } else if (builderTool_ == 4) {
            if (builderSpec_.wallCount >= data::kMaxCustomWalls) { std::snprintf(builderMsg_, sizeof(builderMsg_), "MAX 6 WALLS"); builderHasAnchor_ = false; }
            else if (!builderHasAnchor_) { builderHasAnchor_ = true; builderAnchorX_ = qx; builderAnchorYHalf_ = qyH; std::snprintf(builderMsg_, sizeof(builderMsg_), "WALL: TAP END POINT"); }
            else {
                if (std::hypot(static_cast<float>(qx - builderAnchorX_), static_cast<float>(qyH - builderAnchorYHalf_) * 2.0f) >= 12.0f) {
                    builderSpec_.walls[builderSpec_.wallCount++] = { builderAnchorX_, builderAnchorYHalf_, qx, qyH }; mod = true;
                    std::snprintf(builderMsg_, sizeof(builderMsg_), "PLACED WALL %d/6", static_cast<int>(builderSpec_.wallCount));
                } else std::snprintf(builderMsg_, sizeof(builderMsg_), "WALL TOO SHORT");
                builderHasAnchor_ = false;
            }
        } else if (builderTool_ == 5) {
            if (builderSpec_.socketCount < data::kMaxCustomSockets) {
                builderSpec_.sockets[builderSpec_.socketCount++] = { qx, qyH }; mod = true;
                std::snprintf(builderMsg_, sizeof(builderMsg_), "PLACED SOCKET %d/6", static_cast<int>(builderSpec_.socketCount));
            } else std::snprintf(builderMsg_, sizeof(builderMsg_), "MAX 6 SOCKETS");
        } else if (builderTool_ == 6) {
            if (!builderHasAnchor_) { builderHasAnchor_ = true; builderAnchorX_ = qx; builderAnchorYHalf_ = qyH; std::snprintf(builderMsg_, sizeof(builderMsg_), "WARP: TAP PORTAL B"); }
            else {
                builderSpec_.warpAX = builderAnchorX_; builderSpec_.warpAYHalf = builderAnchorYHalf_;
                builderSpec_.warpBX = qx; builderSpec_.warpBYHalf = qyH;
                builderSpec_.flags |= data::kCustomFlagWarpPair; builderHasAnchor_ = false; mod = true;
                std::snprintf(builderMsg_, sizeof(builderMsg_), "WARP PAIR LINKED!");
            }
        } else if (builderTool_ == 7) {
            if (eraseNearestPiece(builderSpec_, bx, by)) { mod = true; std::snprintf(builderMsg_, sizeof(builderMsg_), "ERASED OBJECT"); }
            else std::snprintf(builderMsg_, sizeof(builderMsg_), "NOTHING NEAR TAP");
        }
        if (mod) { syncBuilderWorld(world); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, builderTool_, 0}); }
        else bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.7f, builderTool_, 0});
    } else if (!touchDown) {
        builderCanvasHeld_ = false;
    }

    int hitBtn = -1;
    if (touchDown) {
        for (const auto& b : kToolBtns)
            if (tx >= static_cast<int>(b.x) && tx < static_cast<int>(b.x + b.w) &&
                ty >= static_cast<int>(b.y) && ty < static_cast<int>(b.y + b.h)) { hitBtn = b.id; break; }
    }
    if (touchDown) {
        if (pressedBuilderBtn_ < 0 && hitBtn >= 0) pressedBuilderBtn_ = hitBtn;
        else if (pressedBuilderBtn_ >= 0 && hitBtn != pressedBuilderBtn_) pressedBuilderBtn_ = -1;
    } else if (pressedBuilderBtn_ >= 0) {
        const int id = pressedBuilderBtn_; pressedBuilderBtn_ = -1;
        if (id <= 7) { builderTool_ = id; builderHasAnchor_ = false; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, id, 0}); }
        else if (id == 8) { builderSpec_.biomeId = static_cast<uint8_t>((builderSpec_.biomeId + 1u) % static_cast<uint8_t>(data::BiomeId::Count)); syncBuilderWorld(world); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 8, 0}); }
        else if (id == 9) { builderSpec_.heightMode = static_cast<uint8_t>((builderSpec_.heightMode + 1u) % 3u); syncBuilderWorld(world); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 9, 0}); }
        else if (id == 10) {
            const uint8_t cur = builderSpec_.flags & static_cast<uint8_t>(data::kCustomFlagLeftRamp | data::kCustomFlagRightRamp);
            const uint8_t nxt = (cur == 0u) ? data::kCustomFlagLeftRamp : ((cur == data::kCustomFlagLeftRamp) ? data::kCustomFlagRightRamp : ((cur == data::kCustomFlagRightRamp) ? static_cast<uint8_t>(data::kCustomFlagLeftRamp | data::kCustomFlagRightRamp) : 0u));
            builderSpec_.flags = static_cast<uint8_t>((builderSpec_.flags & ~(data::kCustomFlagLeftRamp | data::kCustomFlagRightRamp)) | nxt);
            syncBuilderWorld(world); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 10, 0});
        } else if (id == 11) {
            const char* name = cyclePocketType(builderSpec_.flags, data::kCustomFlagLeftPkt, builderSpec_.leftPocketKind);
            std::snprintf(builderMsg_, sizeof(builderMsg_), "LEFT POCKET: %s", name);
            syncBuilderWorld(world); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 11, 0});
        } else if (id == 18) {
            const char* name = cyclePocketType(builderSpec_.flags, data::kCustomFlagRightPkt, builderSpec_.rightPocketKind);
            std::snprintf(builderMsg_, sizeof(builderMsg_), "RIGHT POCKET: %s", name);
            syncBuilderWorld(world); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 0.9f, 18, 0});
        } else if (id == 12) { builderMode_ = 1; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 12, 0}); }
        else if (id == 13) {
            const bool empty = (builderSpec_.bumperCount == 0 && builderSpec_.gearCount == 0 && builderSpec_.moverCount == 0 &&
                                builderSpec_.dropCount == 0 && builderSpec_.wallCount == 0 && builderSpec_.socketCount == 0);
            if (empty) {
                char keep[data::kMaxCustomNameLen + 1]{}; std::snprintf(keep, sizeof(keep), "%s", builderSpec_.name);
                builderSpec_ = data::makeDefaultCustomTable(); std::snprintf(builderSpec_.name, sizeof(builderSpec_.name), "%s", keep);
                std::snprintf(builderMsg_, sizeof(builderMsg_), "LOADED DEFAULT LAYOUT");
            } else {
                builderSpec_.bumperCount = builderSpec_.gearCount = builderSpec_.moverCount = 0;
                builderSpec_.dropCount = builderSpec_.wallCount = builderSpec_.socketCount = 0;
                builderSpec_.flags &= static_cast<uint8_t>(~data::kCustomFlagWarpPair);
                std::snprintf(builderMsg_, sizeof(builderMsg_), "CLEARED! TAP AGAIN: DEFAULT");
            }
            builderHasAnchor_ = false; syncBuilderWorld(world); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 13, 0});
        } else if (id == 14) { syncBuilderWorld(world); builderMode_ = 2; bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 14, 0}); }
        else if (id == 15) {
            if (data::saveCustomTableFile(builderSpec_, builderFilePath_, sizeof(builderFilePath_))) {
                refreshCustomTablesList(); std::snprintf(builderMsg_, sizeof(builderMsg_), "SAVED %s!", builderSpec_.name);
                bus.push({core::EventType::CardCast, 119.0f, 150.0f, 1.0f, 0, 5});
            } else std::snprintf(builderMsg_, sizeof(builderMsg_), "SD SAVE FAILED");
        } else if (id == 16) { startCustomFreePlayFlow(builderSpec_, true, state, world, boss, rng); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 16, 0}); }
        else if (id == 17) { freePlayTab_ = 1; enterScreen(AppScreen::FreePlay); bus.push({core::EventType::UiClick, 0.0f, 0.0f, 1.0f, 17, 0}); }
    }
}

}
