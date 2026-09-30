#pragma once

#include "ActorShell.h"
#include "ActorShellPipeline.h"

#include <eventloop/DefaultExecutor.h>
#include <eventloop/DefaultEventLoop.h>
#include <common/DefaultAttributeMap.h>
#include <memory>
#include <absl/functional/any_invocable.h>

namespace uranus::actor {

    using eventloop::DefaultExecutor;
    using eventloop::DefaultEventLoop;
    using eventloop::ExecutorID;
    using std::enable_shared_from_this;
    using std::shared_ptr;
    using std::unique_ptr;
    using std::make_unique;
    using absl::AnyInvocable;

    class DataAsset;

    using ActorHandle = unique_ptr<BaseActor, AnyInvocable<void(BaseActor *)>>;


    class ACTOR_API AbstractActorShell : public ActorShell,
                                         public DefaultAttributeMap,
                                         public DefaultExecutor<Envelope>,
                                         public enable_shared_from_this<AbstractActorShell> {

    public:
        AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id);
        ~AbstractActorShell() override;

        [[nodiscard]] BaseActor *GetActor() const override;
        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        [[nodiscard]] ActorShellPipeline *GetPipeline() const;

        template<class T, class... Args>
        requires std::derived_from<T, ActorShellPipeline>
        void SetPipeline(Args &&...args);

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        void InitialActor(ActorHandle &&actor, const DataAsset *data);
        void Start() override;

    protected:
        void Dispose() override;

        void ProcessExecutable(Envelope &&evl) override;

    private:
        ActorHandle handle_;
        unique_ptr<ActorShellPipeline> pipeline_;
    };

    template<class T, class ... Args>
    requires std::derived_from<T, ActorShellPipeline>
    void AbstractActorShell::SetPipeline(Args &&...args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<T>(std::forward<Args>(args)...);
    }
}
