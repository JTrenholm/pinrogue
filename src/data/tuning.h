#pragma once

namespace cfg {
    struct TuningConfig {
        float gravityMps2 = 19.5f;          // 14.0 = floaty, 24.0 = heavy arcade
        float flipperUpRadPerSec = 24.0f;   // 16.0 = sluggish, 30.0 = snappy arcade
        float flipperDownRadPerSec = -14.0f;// -10.0 = soft drop, -18.0 = fast reset
        float flipperMaxTorqueNm = 48.0f;   // 25.0 = weak, 65.0 = powerhouse
        float flipperRestitution = 0.22f;   // 0.10 = dead cradle, 0.45 = bouncy
        float ballRestitution = 0.45f;      // 0.30 = heavy steel, 0.70 = superball
        float ballFriction = 0.08f;         // 0.02 = slick ice, 0.20 = grippy
        float ballLinearDamping = 0.04f;    // 0.00 = zero drag, 0.12 = sluggish
        float ballMaxSpeedMps = 26.0f;      // safety velocity clamp (m/s)
        float bumperImpulseNs = 4.6f;       // 2.8 = gentle tap, 6.5 = violent kick
        float slingshotImpulseNs = 4.2f;    // 2.5 = mild, 6.0 = chaotic
        float plungerMaxImpulseNs = 7.4f;   // 5.5 = short orbit, 9.5 = rocket
        float nudgeImpulseNs = 2.4f;        // 1.2 = subtle, 3.8 = heavy shove
        float ballSaveSec = 8.0f;           // 0.0 = off, 12.0 = generous
        float cameraLerpPerSec = 9.5f;      // 5.0 = dreamy lag, 16.0 = tight lock
        int   hitStopFrames = 2;            // 0 = none, 4 = heavy impact freeze
        float shakeScale = 1.0f;            // 0.0 = off, 1.5 = intense arcade
        bool  showWireframes = false;
        bool  godModeNoDrain = false;
        bool  sfxEnabled = true;
    };

    inline TuningConfig defaultTuning() { return TuningConfig{}; }
}
