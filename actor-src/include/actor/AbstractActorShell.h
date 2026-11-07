#pragma once

#include "ActorShell.h"
#include "ActorShellPipeline.h"
#include "BaseActor.h"

#include <memory>
#include <absl/functional/any_invocable.h>
#include <common/DefaultAttributeMap.h>
#include <eventloop/DefaultEventLoop.h>
#include <eventloop/DefaultExecutor.h>


namespace uranus::actor {

    using eventloop::DefaultExecutor;
    using std::shared_ptr;
    using std::unique_ptr;
    using std::make_unique;
    using absl::AnyInvocable;

    class ACTOR_API AbstractActorShell : public ActorShell,
                                         public DefaultAttributeMap,
                                         public DefaultExecutor<Envelope> {
    public:
        using ActorHandle = unique_ptr<BaseActor, AnyInvocable<void(BaseActor *)>>;

        explicit AbstractActorShell(GameWorld *world);
        ~AbstractActorShell() override;

        [[nodiscard]] BaseActor *GetActor() const;
        [[nodiscard]] ActorShellPipeline *GetPipeline() const;

        [[nodiscard]] GameWorld *GetWorld() const override;
        [[nodiscard]] ServerModule *GetModule(const string &name) const override;

        template<class Derived, class... Args>
        requires std::derived_from<Derived, ActorShellPipeline>
        void SetPipeline(Args &&... args);

        void SendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void SendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void SendResponse(int flag, int64_t target, int64_t sess, uint32_t tick, PackageUnique &&pkg) override;

        void PushRunnable(AnyInvocable<void()> &&func) override;

        void InitialActor(ActorHandle &&actor);
        void Start() override;

    protected:
        void HandleExecutable(Envelope &&evl) override;

        void Dispose() override;

    private:
        ActorHandle handle_;
        unique_ptr<ActorShellPipeline> pipeline_;
    };

    template<class Derived, class... Args>
    requires std::derived_from<Derived, ActorShellPipeline>
    void AbstractActorShell::SetPipeline(Args &&... args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Derived>(std::forward<Args>(args)...);
    }
}
