#pragma once

#include "runtime.export.h"

#include <common/noncopy.h>

namespace uranus::runtime {

    class RUNTIME_API LogicConfig {

        friend class ConfigManager;

    public:
        LogicConfig();
        virtual ~LogicConfig();

        DISABLE_COPY_MOVE(LogicConfig)

        [[nodiscard]] virtual const char *GetConfigPath() const noexcept = 0;

    protected:
        virtual int Load() = 0;
    };
}
