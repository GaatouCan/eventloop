#pragma once

#include "actor/actor.export.h"

#include <common/noncopy.h>


namespace uranus::actor {

    class GameWorld;

    /***************************************************************************
     * 由 GameWorld 持有的运行时模块，供多个 Actor 按名称查找。
     * 使用 GameWorldEngine 时，先注册依赖，再注册使用这些依赖的模块。
     **************************************************************************/
    class ACTOR_API ServerModule {

    public:
        ServerModule() = delete;

        explicit ServerModule(GameWorld *world);
        virtual ~ServerModule();

        DISABLE_COPY_MOVE(ServerModule)

        // 返回稳定且唯一的注册名。GET_MODULE 按传入的类型名查找，GAMEWORLD_MODULE 可生成对应实现。
        virtual const char *name() const = 0;

        // 世界按注册顺序同步调用，所有模块启动后才进入事件循环。不要在此等待工作线程处理任务。
        virtual void onStart() = 0;

        // 在事件循环停机前按注册逆序调用，停止接收新工作并发起资源清理。
        virtual void onTerminate() = 0;

        [[nodiscard]] GameWorld *getWorld() const noexcept;

    private:
        GameWorld * const world_;
    };
}

#define GAMEWORLD_MODULE(module) \
    DISABLE_COPY_MOVE(module) \
    [[nodiscard]] constexpr const char *name() const noexcept override { return #module; }
