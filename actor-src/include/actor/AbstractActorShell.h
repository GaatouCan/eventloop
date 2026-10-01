#pragma once

#include "ActorShell.h"
#include "ActorShellPipeline.h"
#include "BaseActor.h"
#include "GameWorld.h"
#include "ServerModule.h"

#include <memory>
#include <absl/functional/any_invocable.h>
#include <common/DefaultAttributeMap.h>
#include <eventloop/DefaultEventLoop.h>
#include <eventloop/DefaultExecutor.h>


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

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    class AbstractActorShell : public ActorShell,
                               public DefaultAttributeMap,
                               public DefaultExecutor<Envelope>,
                               public enable_shared_from_this<AbstractActorShell<ActorType, HandlerType>> {
    public:
        using ActorHandle = unique_ptr<ActorType, AnyInvocable<void(ActorType *)> >;

        AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id);
        ~AbstractActorShell() override;

        [[nodiscard]] ActorType *GetActor() const;
        [[nodiscard]] ActorShellPipeline<ActorType, HandlerType> *GetPipeline() const;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        template<class Derived, class... Args>
        requires std::derived_from<Derived, ActorShellPipeline<ActorType, HandlerType> >
        void SetPipeline(Args &&... args);

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        void InitialActor(ActorHandle &&actor, const DataAsset *data);
        void Start() override;

    protected:
        void ProcessExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        ActorHandle handle_;
        unique_ptr<ActorShellPipeline<ActorType, HandlerType> > pipeline_;
    };

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    AbstractActorShell<ActorType, HandlerType>::AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : DefaultExecutor(loop, id) {
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    AbstractActorShell<ActorType, HandlerType>::~AbstractActorShell() = default;

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ActorType *AbstractActorShell<ActorType, HandlerType>::GetActor() const {
        return handle_.get();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    GameWorld *AbstractActorShell<ActorType, HandlerType>::GetWorld() const {
        return dynamic_cast<GameWorld *>(this->GetEventLoop());
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ServerModule *AbstractActorShell<ActorType, HandlerType>::GetModule(const string &name) const {
        if (const auto *world = dynamic_cast<GameWorld *>(this->GetEventLoop())) {
            return world->GetModule(name);
        }
        return nullptr;
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ActorShellPipeline<ActorType, HandlerType> *AbstractActorShell<ActorType, HandlerType>::GetPipeline() const {
        return pipeline_.get();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    template<class Derived, class... Args>
    requires std::derived_from<Derived, ActorShellPipeline<ActorType, HandlerType>>
    void AbstractActorShell<ActorType, HandlerType>::SetPipeline(Args &&... args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Derived>(std::forward<Args>(args)...);
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
        pipeline_->SendPackage(flag, target, std::move(pkg));
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::InitialActor(ActorHandle &&actor, const DataAsset *data) {
        handle_ = std::move(actor);
        handle_->OnInitial(data);

        pipeline_->FireShellInitial();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::Start() {
        DefaultExecutor::Start();
        handle_->OnStart();

        pipeline_->FireShellActive();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::Dispose() {
        DefaultExecutor::Dispose();
        handle_->OnTerminate();

        pipeline_->FireShellInactive();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::ProcessExecutable(Envelope &&evl) {
        pipeline_->FireEnvelope(std::move(evl));
    }
}
