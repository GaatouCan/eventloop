#pragma once

#include "actor/ActorShell.h"
#include "actor/ActorShellPipeline.h"

// #include <mimalloc.h>
#include <absl/functional/any_invocable.h>
#include <common/DefaultAttributeMap.h>
#include <eventloop/DefaultEventLoop.h>


namespace uranus::actor {

    using common::DefaultAttributeMap;
    using eventloop::DefaultExecutor;
    using eventloop::ExecutorID;
    using std::error_code;
    using std::unique_ptr;
    using std::make_unique;
    using absl::AnyInvocable;

    class GameWorld;
    class DataAsset;
    // class ActorShellObject;

    class ACTOR_API AbstractActorShell : public ActorShell,
                                         public DefaultAttributeMap,
                                         public DefaultExecutor<Envelope> {

        // friend class ActorShellObject;

    public:
        using ActorHandle = unique_ptr<BaseActor, AnyInvocable<void(BaseActor *)> >;

        AbstractActorShell() = delete;

        AbstractActorShell(GameWorld *world, const ExecutorID &eid);
        ~AbstractActorShell() override;

        DISABLE_COPY_MOVE(AbstractActorShell)

        [[nodiscard]] GameWorld *getWorld() const override;
        [[nodiscard]] ServerModule *getModule(const string &name) const override;

        [[nodiscard]] BaseActor *getActor() const override;
        [[nodiscard]] ActorShellPipeline *pipeline() const;

        template<class Derived, class... Args>
        requires std::derived_from<Derived, ActorShellPipeline>
        void setPipeline(Args &&... args);

        void start() override;

        void pushEnvelope(Envelope &&evl) override;
        void runInThread(Runnable &&func) override;

        void sendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        error_code sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

        // [[nodiscard]] mi_heap_t *heap();

    protected:
        virtual void initialActor(ActorHandle &&handle);

        void dispose() override;

        void handleExecutable(Envelope &&evl) noexcept override;
        void disposeExecutable(Envelope &&evl) noexcept override;

    private:
        // struct MiHeapDeleter {
        //     void operator()(mi_heap_t *heap) const noexcept {
        //         mi_heap_delete(heap);
        //     }
        // };
        // unique_ptr<mi_heap_t, MiHeapDeleter> heap_;

        ActorHandle handle_;
        unique_ptr<ActorShellPipeline> pipeline_;
    };

    template<class Derived, class... Args>
    requires std::derived_from<Derived, ActorShellPipeline>
    void AbstractActorShell::setPipeline(Args &&... args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Derived>(std::forward<Args>(args)...);
    }
}
