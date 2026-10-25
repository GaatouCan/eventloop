#pragma once

#include "actor.export.h"

#include <concepts>
#include <cstdint>
#include <common/noncopy.h>


namespace uranus::actor {

    class ActorContext;
    class Package;
    class DataAsset;

    class ACTOR_API BaseActor {

    public:
        BaseActor() = delete;

        explicit BaseActor(ActorContext *ctx);
        virtual ~BaseActor();

        DISABLE_COPY_MOVE(BaseActor)

        [[nodiscard]] ActorContext *GetActorContext() const { return ctx_; }

        virtual void OnInitial(const DataAsset *data);
        virtual void OnStart();
        virtual void OnTerminate();

        virtual void OnPackage(int32_t flag, int64_t src, Package *pkg) = 0;

        /** 收到 rpc 请求；处理完成后以同一 sess 调用 SendResponse 回包，默认不处理 */
        virtual void OnRequest(int32_t flag, int64_t src, int64_t sess, Package *pkg);

    private:
        ActorContext * const ctx_;
    };

    template<class T>
    concept ActorType = std::derived_from<T, BaseActor>;
}
