#pragma once

#include "ActorContext.h"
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
    using absl::flat_hash_map;

    template<ActorType Type, ActorShellHandlerType Handler>
    class ActorShell : public ActorContext,
                               public DefaultAttributeMap,
                               public DefaultExecutor<Envelope> {
    public:
        using ActorHandle = unique_ptr<Type, AnyInvocable<void(Type *)>>;

        ActorShell(GameWorld *world, const ExecutorID &id);
        ~ActorShell() override;

        [[nodiscard]] Type *GetActor() const;
        [[nodiscard]] ActorShellPipeline<Type, Handler> *GetPipeline() const;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        void PushEnvelope(Envelope &&evl);

        template<class Derived, class... Args>
        requires std::derived_from<Derived, ActorShellPipeline<Type, Handler> >
        void SetPipeline(Args &&... args);

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

        void InitialActor(ActorHandle &&actor);
        void Start() override;

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        ActorHandle handle_;
        unique_ptr<ActorShellPipeline<Type, Handler>> pipeline_;
    };

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ActorShell<ActorType, HandlerType>::ActorShell(GameWorld *world, const ExecutorID &id)
        : DefaultExecutor(world, id) {
        DefaultExecutor::OnTimeout(Envelope::FromTimer);
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ActorShell<ActorType, HandlerType>::~ActorShell() = default;

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ActorType *ActorShell<ActorType, HandlerType>::GetActor() const {
        return handle_.get();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    GameWorld *ActorShell<ActorType, HandlerType>::GetWorld() const {
        return dynamic_cast<GameWorld *>(this->GetEventLoop());
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ServerModule *ActorShell<ActorType, HandlerType>::GetModule(const string &name) const {
        if (const auto *world = dynamic_cast<GameWorld *>(this->GetEventLoop())) {
            return world->GetModule(name);
        }
        return nullptr;
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::PushEnvelope(Envelope &&evl) {
        this->Execute(std::move(evl));
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    ActorShellPipeline<ActorType, HandlerType> *ActorShell<ActorType, HandlerType>::GetPipeline() const {
        return pipeline_.get();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    template<class Derived, class... Args>
    requires std::derived_from<Derived, ActorShellPipeline<ActorType, HandlerType>>
    void ActorShell<ActorType, HandlerType>::SetPipeline(Args &&... args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Derived>(std::forward<Args>(args)...);
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::SendPackage(int flag, int64_t target, PackageUnique &&pkg) {
        pipeline_->SendPackage(flag, target, std::move(pkg));
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::SendRequest(
        int flag,
        int64_t target,
        int64_t sess,
        PackageUnique &&pkg
    ) {
        pipeline_->SendRequest(flag, target, sess, std::move(pkg));
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::SendResponse(
        int flag,
        int64_t target,
        int64_t sess,
        PackageUnique &&pkg
    ) {
        pipeline_->SendResponse(flag, target, sess, std::move(pkg));
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::InitialActor(ActorHandle &&actor) {
        handle_ = std::move(actor);
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::Start() {
        DefaultExecutor::Start();
        pipeline_->FireShellActive();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::Dispose() {
        DefaultExecutor::Dispose();
        pipeline_->FireShellInactive();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void ActorShell<ActorType, HandlerType>::HandleExecutable(Envelope &&evl) {
        pipeline_->FireEnvelope(std::move(evl));
    }
}
