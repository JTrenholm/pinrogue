#pragma once

namespace cfg {
    // Tier 1: Immutable Hardware & World Laws
    constexpr int kTopScreenWidthPx = 400;
    constexpr int kTopScreenHeightPx = 240;
    constexpr int kBezelWidthPx = 60;

    constexpr int kBottomScreenWidthPx = 320;
    constexpr int kBottomScreenHeightPx = 240;

    constexpr int kBoardWidthPx = 260;
    constexpr int kBoardHeightPx = 380;

    constexpr float kPixelsPerMeter = 32.0f;
    constexpr int kFixedFps = 60;
    constexpr float kFixedDtSec = 1.0f / 60.0f;
    constexpr int kPhysicsSubSteps = 2;
    constexpr float kSubStepDtSec = 1.0f / 120.0f;
    constexpr int kBox2DVelIters = 8;
    constexpr int kBox2DPosIters = 3;

    // Fixed Pool Capacities (zero runtime heap allocations)
    constexpr int kMaxBalls = 8;
    constexpr int kMaxParticles = 192;
    constexpr int kMaxShockwaves = 12;
    constexpr int kMaxFloatingTexts = 24;
    constexpr int kMaxEvents = 64;
    constexpr int kMaxSockets = 6;
    constexpr int kMaxMinions = 8;
    constexpr int kMaxBarriers = 4;

    // Tier 2: Derived Constants
    constexpr int kViewportXStartPx = kBezelWidthPx;
    constexpr int kViewportWidthPx = kTopScreenWidthPx - 2 * kBezelWidthPx;
    constexpr int kViewportHeightPx = kTopScreenHeightPx;

    constexpr int kBoardOffsetInViewportPx = (kViewportWidthPx - kBoardWidthPx) / 2;
    constexpr int kCameraMaxYPx = kBoardHeightPx - kViewportHeightPx;

    constexpr float pxToM(float px) { return px / kPixelsPerMeter; }
    constexpr float mToPx(float m) { return m * kPixelsPerMeter; }
} // namespace cfg
