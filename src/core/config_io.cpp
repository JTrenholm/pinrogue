#include "core/config_io.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>

namespace core {
namespace {

char* trimInPlace(char* s) {
    while (*s && std::isspace(static_cast<unsigned char>(*s))) {
        ++s;
    }
    std::size_t len = std::strlen(s);
    while (len > 0 && std::isspace(static_cast<unsigned char>(s[len - 1]))) {
        s[--len] = '\0';
    }
    return s;
}

bool parseBool(const char* v) {
    return (v[0] == '1' || v[0] == 't' || v[0] == 'T' || v[0] == 'y' || v[0] == 'Y');
}

void ensureParentDirs(const char* path) {
    char buf[256];
    std::size_t len = std::strlen(path);
    if (len == 0 || len >= sizeof(buf)) {
        return;
    }
    std::memcpy(buf, path, len + 1);

    for (std::size_t i = 1; i < len; ++i) {
        if (buf[i] == '/') {
            if (buf[i - 1] == ':') {
                continue;
            }
            buf[i] = '\0';
            ::mkdir(buf, 0777);
            buf[i] = '/';
        }
    }
}

} // namespace

bool loadTuningConfig(const char* path, cfg::TuningConfig& outCfg) {
    outCfg = cfg::defaultTuning();
    if (!path || !path[0]) {
        return false;
    }

    std::FILE* f = std::fopen(path, "r");
    if (!f) {
        return false;
    }

    char line[256];
    while (std::fgets(line, sizeof(line), f)) {
        char* s = trimInPlace(line);
        if (s[0] == '\0' || s[0] == '#') {
            continue;
        }
        char* eq = std::strchr(s, '=');
        if (!eq) {
            continue;
        }
        *eq = '\0';
        char* key = trimInPlace(s);
        char* val = trimInPlace(eq + 1);
        if (key[0] == '\0' || val[0] == '\0') {
            continue;
        }

        if (std::strcmp(key, "gravityMps2") == 0)              outCfg.gravityMps2 = std::strtof(val, nullptr);
        else if (std::strcmp(key, "flipperUpRadPerSec") == 0)  outCfg.flipperUpRadPerSec = std::strtof(val, nullptr);
        else if (std::strcmp(key, "flipperDownRadPerSec") == 0)outCfg.flipperDownRadPerSec = std::strtof(val, nullptr);
        else if (std::strcmp(key, "flipperMaxTorqueNm") == 0)  outCfg.flipperMaxTorqueNm = std::strtof(val, nullptr);
        else if (std::strcmp(key, "flipperRestitution") == 0)  outCfg.flipperRestitution = std::strtof(val, nullptr);
        else if (std::strcmp(key, "ballRestitution") == 0)     outCfg.ballRestitution = std::strtof(val, nullptr);
        else if (std::strcmp(key, "ballFriction") == 0)        outCfg.ballFriction = std::strtof(val, nullptr);
        else if (std::strcmp(key, "ballLinearDamping") == 0)   outCfg.ballLinearDamping = std::strtof(val, nullptr);
        else if (std::strcmp(key, "ballMaxSpeedMps") == 0)     outCfg.ballMaxSpeedMps = std::strtof(val, nullptr);
        else if (std::strcmp(key, "bumperImpulseNs") == 0)     outCfg.bumperImpulseNs = std::strtof(val, nullptr);
        else if (std::strcmp(key, "slingshotImpulseNs") == 0)  outCfg.slingshotImpulseNs = std::strtof(val, nullptr);
        else if (std::strcmp(key, "plungerMaxImpulseNs") == 0) outCfg.plungerMaxImpulseNs = std::strtof(val, nullptr);
        else if (std::strcmp(key, "nudgeImpulseNs") == 0)      outCfg.nudgeImpulseNs = std::strtof(val, nullptr);
        else if (std::strcmp(key, "ballSaveSec") == 0)         outCfg.ballSaveSec = std::strtof(val, nullptr);
        else if (std::strcmp(key, "cameraLerpPerSec") == 0)    outCfg.cameraLerpPerSec = std::strtof(val, nullptr);
        else if (std::strcmp(key, "hitStopFrames") == 0)       outCfg.hitStopFrames = static_cast<int>(std::strtol(val, nullptr, 10));
        else if (std::strcmp(key, "shakeScale") == 0)          outCfg.shakeScale = std::strtof(val, nullptr);
        else if (std::strcmp(key, "showWireframes") == 0)      outCfg.showWireframes = parseBool(val);
        else if (std::strcmp(key, "godModeNoDrain") == 0)      outCfg.godModeNoDrain = parseBool(val);
        else if (std::strcmp(key, "sfxEnabled") == 0)          outCfg.sfxEnabled = parseBool(val);
    }

    std::fclose(f);
    return true;
}

bool saveTuningConfig(const char* path, const cfg::TuningConfig& c) {
    if (!path || !path[0]) {
        return false;
    }
    ensureParentDirs(path);

    std::FILE* f = std::fopen(path, "w");
    if (!f) {
        return false;
    }

    std::fprintf(f, "# PINROGUE Live Tuning Config\n");
    std::fprintf(f, "gravityMps2=%.3f\n", c.gravityMps2);
    std::fprintf(f, "flipperUpRadPerSec=%.3f\n", c.flipperUpRadPerSec);
    std::fprintf(f, "flipperDownRadPerSec=%.3f\n", c.flipperDownRadPerSec);
    std::fprintf(f, "flipperMaxTorqueNm=%.3f\n", c.flipperMaxTorqueNm);
    std::fprintf(f, "flipperRestitution=%.3f\n", c.flipperRestitution);
    std::fprintf(f, "ballRestitution=%.3f\n", c.ballRestitution);
    std::fprintf(f, "ballFriction=%.3f\n", c.ballFriction);
    std::fprintf(f, "ballLinearDamping=%.3f\n", c.ballLinearDamping);
    std::fprintf(f, "ballMaxSpeedMps=%.3f\n", c.ballMaxSpeedMps);
    std::fprintf(f, "bumperImpulseNs=%.3f\n", c.bumperImpulseNs);
    std::fprintf(f, "slingshotImpulseNs=%.3f\n", c.slingshotImpulseNs);
    std::fprintf(f, "plungerMaxImpulseNs=%.3f\n", c.plungerMaxImpulseNs);
    std::fprintf(f, "nudgeImpulseNs=%.3f\n", c.nudgeImpulseNs);
    std::fprintf(f, "ballSaveSec=%.3f\n", c.ballSaveSec);
    std::fprintf(f, "cameraLerpPerSec=%.3f\n", c.cameraLerpPerSec);
    std::fprintf(f, "hitStopFrames=%d\n", c.hitStopFrames);
    std::fprintf(f, "shakeScale=%.3f\n", c.shakeScale);
    std::fprintf(f, "showWireframes=%d\n", c.showWireframes ? 1 : 0);
    std::fprintf(f, "godModeNoDrain=%d\n", c.godModeNoDrain ? 1 : 0);
    std::fprintf(f, "sfxEnabled=%d\n", c.sfxEnabled ? 1 : 0);

    std::fclose(f);
    return true;
}

} // namespace core
