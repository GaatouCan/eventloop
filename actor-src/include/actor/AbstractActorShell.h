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

    template<ActorType T, ActorShellHandlerType H>
    class AbstractActorShell : public ActorShell,
                               public DefaultAttributeMap,
                               public DefaultExecutor<Envelope>,
                               public enable_shared_from_this<AbstractActorShell<T, H> > {
    public:
        using ActorHandle = unique_ptr<T, AnyInvocable<void(T *)> >;

        AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id);
        ~AbstractActorShell() override;

        [[nodiscard]] T *GetActor() const;
        [[nodiscard]] ActorShellPipeline<T, H> *GetPipeline() const;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        template<class Derived, class... Args>
        requires std::derived_from<Derived, ActorShellPipeline<T, H> >
        void SetPipeline(Args &&... args);

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;

        void InitialActor(ActorHandle &&actor, const DataAsset *data);
        void Start() override;

    protected:
        void ProcessExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        ActorHandle handle_;
        unique_ptr<ActorShellPipeline<T, H> > pipeline_;
    };

    template<ActorType T, ActorShellHandlerType H>
    AbstractActorShell<T, H>::AbstractActorShell(DefaultEventLoop<Envelope> *loop, const ExecutorID &id)
        : DefaultExecutor(loop, id) {
    }

    template<ActorType T, ActorShellHandlerType H>
    AbstractActorShell<T, H>::~AbstractActorShell() = default;

    template<ActorType T, ActorShellHandlerType H>
    T *AbstractActorShell<T, H>::GetActor() const {
        return handle_.get();
    }

    template<ActorType T, ActorShellHandlerType H>
    GameWorld *AbstractActorShell<T, H>::GetWorld() const {
        return dynamic_cast<GameWorld *>(this->GetEventLoop());
    }

    template<ActorType T, ActorShellHandlerType H>
    ServerModule *AbstractActorShell<T, H>::GetModule(const string &name) const {
        if (const auto *world = dynamic_cast<GameWorld *>(this->GetEventLoop())) {
            return world->GetModule(name);
        }
        return nullptr;
    }

    template<ActorType T, ActorShellHandlerType H>
    ActorShellPipeline<T, H> *AbstractActorShell<T, H>::GetPipeline() const {
        return pipeline_.get();
    }

    template<ActorType T, ActorShellHandlerType H>
    template<class Derived, class... Args>
    requires std::derived_from<Derived, ActorShellPipeline<T, H> >
    void AbstractActorShell<T, H>::SetPipeline(Args &&... args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Derived>(std::forward<Args>(args)...);
    }

    template<ActorType T, ActorShellHandlerType H>
    void AbstractActorShell<T, H>::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
        pipeline_->SendPackage(flag, target, std::move(pkg));
    }

    template<ActorType T, ActorShellHandlerType H>
    void AbstractActorShell<T, H>::InitialActor(ActorHandle &&actor, const DataAsset *data) {
        handle_ = std::move(actor);
        handle_->OnInitial(data);
    }

    template<ActorType T, ActorShellHandlerType H>
    void AbstractActorShell<T, H>::Start() {
        DefaultExecutor::Start();
        handle_->OnStart();

        pipeline_->FireShellActive();
    }

    template<ActorType T, ActorShellHandlerType H>
    void AbstractActorShell<T, H>::Dispose() {
        DefaultExecutor::Dispose();
        handle_->OnTerminate();

        pipeline_->FireShellInactive();
    }

    template<ActorType T, ActorShellHandlerType H>
    void AbstractActorShell<T, H>::ProcessExecutable(Envelope &&evl) {
        pipeline_->FireEnvelope(std::move(evl));
    }
}
