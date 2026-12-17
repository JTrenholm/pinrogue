#pragma once

#include <cmath>

namespace core {
    constexpr float clamp01(float x) {
        return (x < 0.0f) ? 0.0f : ((x > 1.0f) ? 1.0f : x);
    }

    constexpr float lerp(float a, float b, float t) {
        return a + (b - a) * t;
    }

    constexpr float easeOutCubic(float t) {
        float u = 1.0f - clamp01(t);
        return 1.0f - u * u * u;
    }

    constexpr float easeInOutQuad(float t) {
        float c = clamp01(t);
        return (c < 0.5f) ? (2.0f * c * c)
                          : (1.0f - 2.0f * (1.0f - c) * (1.0f - c));
    }

    constexpr float easeOutBack(float t, float s = 1.70158f) {
        float u = clamp01(t) - 1.0f;
        return 1.0f + (s + 1.0f) * u * u * u + s * u * u;
    }

    struct SpringFloat {
        float value = 0.0f;
        float target = 0.0f;
        float velocity = 0.0f;
        float stiffness = 180.0f;
        float damping = 18.0f;

        void step(float dtSec) {
            float delta = target - value;
            float force = stiffness * delta - damping * velocity;
            velocity += force * dtSec;
            value += velocity * dtSec;
        }

        void impulse(float deltaVel) {
            velocity += deltaVel;
        }
    };

    struct SmoothCounter {
        float current = 0.0f;
        int target = 0;
        float speed = 12.0f;

        void setImmediate(int val) {
            current = static_cast<float>(val);
            target = val;
        }

        void step(float dtSec) {
            float diff = static_cast<float>(target) - current;
            if (std::fabs(diff) < 0.5f) {
                current = static_cast<float>(target);
                return;
            }
            current += diff * clamp01(speed * dtSec);
        }

        int displayed() const {
            return static_cast<int>(std::lround(current));
        }
    };
} // namespace core
