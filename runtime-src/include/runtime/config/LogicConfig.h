#pragma once

#include "runtime/runtime.export.h"

#include <common/noncopy.h>

namespace uranus::runtime {

    /***************************************************************************
     * 由 ConfigManager 持有的业务配置。应用在启动回调中注册配置，
     * ConfigManager 启动时逐项调用 load，业务模块通过 find 或 findT 查询。
     **************************************************************************/
    class RUNTIME_API LogicConfig {

        friend class ConfigManager;

    public:
        LogicConfig();
        virtual ~LogicConfig();

        DISABLE_COPY_MOVE(LogicConfig)

        // 返回稳定的配置查找键。重复注册相同路径会导致进程退出。
        [[nodiscard]] virtual const char *path() const noexcept = 0;

    protected:
        // 加载并校验此配置。成功返回 0，非零返回值会使 ConfigManager 终止进程。
        virtual int load() = 0;
    };
}
