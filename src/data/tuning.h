#pragma once

namespace cfg {
    struct TuningConfig {
        float gravityMps2 = 13.8f;
        float flipperUpRadPerSec = 30.5f;
        float flipperDownRadPerSec = -19.0f;
        float flipperMaxTorqueNm = 68.0f;
        float flipperRestitution = 0.20f;
        float ballRestitution = 0.32f;
        float ballFriction = 0.06f;
        float ballLinearDamping = 0.04f;
        float ballMaxSpeedMps = 19.0f;
        float bumperImpulseNs = 2.8f;
        float slingshotImpulseNs = 2.4f;
        float plungerMaxImpulseNs = 8.8f;
        float nudgeImpulseNs = 2.4f;
        float ballSaveSec = 6.0f;
        float cameraLerpPerSec = 10.5f;
        int   hitStopFrames = 2;
        float shakeScale = 0.85f;
        bool  showWireframes = false;
        bool  godModeNoDrain = false;
        bool  sfxEnabled = true;
    };

    inline TuningConfig defaultTuning() { return TuningConfig{}; }
}
