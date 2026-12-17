#pragma once

#include "data/tuning.h"

namespace core {

constexpr const char* kDefaultTuningPath = "sdmc:/3ds/pinrogue/tuning.cfg";

bool loadTuningConfig(const char* path, cfg::TuningConfig& outCfg);
bool saveTuningConfig(const char* path, const cfg::TuningConfig& cfgData);

} // namespace core
