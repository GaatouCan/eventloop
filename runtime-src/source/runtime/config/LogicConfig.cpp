#include "runtime/config/LogicConfig.h"

namespace uranus::runtime {
    LogicConfig::LogicConfig(ConfigManager *mgr)
        : mgr_(mgr) {
    }

    LogicConfig::~LogicConfig() = default;
}
