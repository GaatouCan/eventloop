#pragma once

#include "ActorShell.h"
#include "ActorShellPipeline.h"

#include <atomic>
#include <absl/functional/any_invocable.h>
#include <asio/as_tuple.hpp>
#include <asio/strand.hpp>
#include <asio/experimental/concurrent_channel.hpp>
#include <common/DefaultAttributeMap.h>


namespace uranus::actor {

    using common::DefaultAttributeMap;
    using asio::awaitable;
    using asio::strand;
    using default_token = asio::as_tuple_t<asio::use_awaitable_t<>>;
    using std::atomic;
    using std::error_code;
    using std::unique_ptr;
    using std::make_unique;
    using absl::AnyInvocable;

    class GameWorld;
    class DataAsset;

    class ACTOR_API AbstractActorShell : public ActorShell, public DefaultAttributeMap {

    public:
        using ActorHandle = unique_ptr<BaseActor, AnyInvocable<void(BaseActor *)>>;

        AbstractActorShell() = delete;

        explicit AbstractActorShell(GameWorld *world);
        ~AbstractActorShell() override;

        DISABLE_COPY_MOVE(AbstractActorShell)

        [[nodiscard]] virtual bool isInitial() const;
        [[nodiscard]] virtual bool isRunning() const;
        [[nodiscard]] virtual bool isTerminated() const;

        virtual void start();
        virtual void shutdown();

        [[nodiscard]] GameWorld *getWorld() const override;
        [[nodiscard]] ServerModule *getModule(const string &name) const override;

        [[nodiscard]] BaseActor *getActor() const override;
        [[nodiscard]] ActorShellPipeline *pipeline() const;

        template<class Derived, class... Args>
        requires std::derived_from<Derived, ActorShellPipeline>
        void setPipeline(Args &&... args);

        any_io_executor executor() const override;

        void pushEnvelope(Envelope &&evl) override;

        void sendPackage(int flag, int64_t target, PackageUnique &&pkg) override;
        void sendRequest(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;
        void sendResponse(int flag, int64_t target, int64_t sess, PackageUnique &&pkg) override;

    protected:
        virtual void setActor(ActorHandle &&handle);

        virtual awaitable<void> process();
        virtual void terminate();

    protected:
        enum class State {
            kCreated,
            kInitial,
            kStarting,
            kRunning,
            kStopping,
            kTerminated,
        };

        atomic<State> state_;

    private:
        GameWorld *const world_;
        strand<any_io_executor> strand_;
        default_token::as_default_on_t<asio::experimental::concurrent_channel<void(std::error_code, Envelope)>> mailbox_;

        ActorHandle handle_;
        unique_ptr<ActorShellPipeline> pipeline_;
    };

    template<class Derived, class ... Args>
    requires std::derived_from<Derived, ActorShellPipeline>
    void AbstractActorShell::setPipeline(Args &&...args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Derived>(std::forward<Args>(args)...);
    }
}
