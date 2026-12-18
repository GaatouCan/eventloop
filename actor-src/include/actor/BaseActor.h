#pragma once

#include "actor/Package.h"

#include <concepts>
#include <cstdint>
#include <common/noncopy.h>


namespace uranus::actor {

    class ActorContext;
    class Package;
    class DataAsset;

    using PackageUnique = Package::PackageUnique;

    /***************************************************************************
     * 玩家与服务的业务基类。Shell 持有实例，通过入站处理器分派生命周期事件和消息。
     * 同一 Shell 串行处理排队的信封。初始化和启动回调由启动方直接调用，
     * 需要在所属执行器中运行的工作可通过 Shell 排队。
     **************************************************************************/
    class ACTOR_API BaseActor {

    public:
        BaseActor() = delete;

        explicit BaseActor(ActorContext *ctx);
        virtual ~BaseActor();

        DISABLE_COPY_MOVE(BaseActor)

        // 借用创建此 Actor 时传入的上下文，用于访问属性、查询模块和发送消息。
        [[nodiscard]] ActorContext *getContext() const noexcept { return ctx_; }

        // 在实例绑定后、启动前读取可选的初始化数据。需要长期保留的内容应自行复制。
        virtual void onInitial(const DataAsset *data);

        // Shell 激活时调用。核心服务的 onStart 运行时，事件循环尚未启动工作线程。
        virtual void onStart();

        // Shell 停用时清理业务资源。此时不能依赖异步回调继续运行。
        virtual void onTerminate();

        // 处理单向消息。按 flag 中的来源标记解释 src，pkg 由当前信封持有。
        // 回调结束后如需继续使用包内容，请在返回前复制所需数据。
        virtual void onPackage(int32_t flag, int64_t src, Package *pkg) = 0;

        // 处理需要响应的请求。flag 和 src 标识请求来源，pkg 仅供本次调用借用。
        // 返回响应包的所有权，内置入站处理器会沿用原会话 ID 将结果发回请求方。
        virtual PackageUnique onRequest(int32_t flag, int64_t src, Package *pkg) = 0;

        // 启动前将 enableTick_ 设为 true 可接收周期通知。tick 是事件循环的时钟计数。
        virtual void onTick(uint32_t tick) noexcept;

    private:
        ActorContext * const ctx_;

    public:
        bool enableTick_;
    };

    template<class T>
    concept ActorType = std::derived_from<T, BaseActor>;
}
