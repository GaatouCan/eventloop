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

    class ACTOR_API BaseActor {

    public:
        BaseActor() = delete;

        explicit BaseActor(ActorContext *ctx);
        virtual ~BaseActor();

        DISABLE_COPY_MOVE(BaseActor)

        [[nodiscard]] ActorContext *getContext() const noexcept { return ctx_; }

        virtual void onInitial(const DataAsset *data);
        virtual void onStart();
        virtual void onTerminate();

        virtual void onPackage(int32_t flag, int64_t src, Package *pkg) = 0;
        virtual PackageUnique onRequest(int32_t flag, int64_t src, Package *pkg) = 0;

        virtual void onTick(uint32_t tick) noexcept;

    private:
        ActorContext * const ctx_;

    public:
        bool enableTick_;
    };

    template<class T>
    concept ActorType = std::derived_from<T, BaseActor>;
}
