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
    using absl::flat_hash_map;

    class DataAsset;

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    class AbstractActorShell : public ActorShell,
                               public DefaultAttributeMap,
                               public DefaultExecutor<Envelope> {
    public:
        using ActorHandle = unique_ptr<ActorType, AnyInvocable<void(ActorType *)>>;
        // using TimerCallback = AnyInvocable<void(ActorType *, TimePoint)>;

        AbstractActorShell(GameWorld *world, const ExecutorID &id);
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

        // int32_t CreateTimer(TimerCallback &&cb, int64_t tick, int32_t rate = -1);
        // void CancelTimer(int32_t id);

        // void DispatchTimer(int32_t id, TimePoint tp);

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        // struct RepeatedTimer final {
        //     int32_t id;
        //     int32_t rate;
        //     TimerCallback cb;
        // };

        ActorHandle handle_;
        unique_ptr<ActorShellPipeline<ActorType, HandlerType>> pipeline_;

        // IdentAllocator<int32_t, false> timer_id_alloc_;
        // flat_hash_map<int32_t, RepeatedTimer> timer_map_;
    };

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    AbstractActorShell<ActorType, HandlerType>::AbstractActorShell(GameWorld *world, const ExecutorID &id)
        : DefaultExecutor(world, id) {
        DefaultExecutor::OnTimeout(Envelope::FromTimer);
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
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::Start() {
        DefaultExecutor::Start();
        handle_->OnStart();

        pipeline_->FireShellActive();
    }

    // template<ActorType ActorType, ActorShellHandlerType HandlerType>
    // int32_t AbstractActorShell<ActorType, HandlerType>::CreateTimer(
    //     TimerCallback &&cb,
    //     const int64_t tick,
    //     const int32_t rate
    // ) {
    //     if (!this->IsRunning())
    //         return -1;
    //
    //     const int32_t id = timer_id_alloc_.AcquireID();
    //     RepeatedTimer timer{
    //         .id = id,
    //         .rate = rate,
    //         .cb = std::move(cb)
    //     };
    //
    //     timer_map_.insert_or_assign(id, std::move(timer));
    //     this->Timeout(tick, id);
    //
    //     return id;
    // }
    //
    // template<ActorType ActorType, ActorShellHandlerType HandlerType>
    // void AbstractActorShell<ActorType, HandlerType>::CancelTimer(int32_t id) {
    //     timer_map_.erase(id);
    // }
    //
    // template<ActorType ActorType, ActorShellHandlerType HandlerType>
    // void AbstractActorShell<ActorType, HandlerType>::DispatchTimer(int32_t id, TimePoint tp) {
    //     const auto it = timer_map_.find(id);
    //     if (it == timer_map_.end()) {
    //         timer_id_alloc_.RecycleID(id);
    //         return;
    //     }
    //
    //     auto &timer = it->second;
    //
    //     if (timer.rate > 0) {
    //         this->Timeout(timer.rate, timer.id);
    //     }
    //
    //     std::invoke(timer.cb, this->GetActor(), tp);
    //
    //     if (timer.rate <= 0) {
    //         timer_map_.erase(it);
    //         timer_id_alloc_.RecycleID(id);
    //     }
    // }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::Dispose() {
        DefaultExecutor::Dispose();
        handle_->OnTerminate();

        pipeline_->FireShellInactive();
    }

    template<ActorType ActorType, ActorShellHandlerType HandlerType>
    void AbstractActorShell<ActorType, HandlerType>::HandleExecutable(Envelope &&evl) {
        pipeline_->FireEnvelope(std::move(evl));
    }
}
