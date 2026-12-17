#pragma once

#include <cstdint>

namespace core {
    struct Rng {
        uint32_t state = 0x9E3779B9u;

        void seed(uint32_t s) {
            state = (s != 0u) ? s : 0x9E3779B9u;
        }

        uint32_t nextU32() {
            uint32_t x = state;
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
            state = x;
            return x;
        }

        int rangeInt(int minInc, int maxInc) {
            if (maxInc <= minInc) return minInc;
            uint32_t span = static_cast<uint32_t>(maxInc - minInc) + 1u;
            return minInc + static_cast<int>(nextU32() % span);
        }

        float rangeFloat(float minVal, float maxVal) {
            constexpr float kInvMax = 1.0f / 4294967295.0f;
            float t = static_cast<float>(nextU32()) * kInvMax;
            return minVal + t * (maxVal - minVal);
        }

        bool chance(float prob01) {
            return rangeFloat(0.0f, 1.0f) < prob01;
        }
    };
} // namespace core
