#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/Envelope.h"

#include <absl/container/flat_hash_map.h>
#include <asio/execution_context.hpp>
#include <asio/execution/blocking.hpp>
#include <asio/execution/context.hpp>

#include <common/IdentAllocator.h>


namespace uranus::actor::async {

    using absl::flat_hash_map;
    using asio::execution_context;
    using asio::execution::blocking_t;
    using asio::execution::context_t;

    class AsyncObject;

    class ACTOR_API AsyncActorShell : public AbstractActorShell, public execution_context {

        struct PendingNode final {
            AsyncObject *obj = nullptr;
            uint32_t count = 0;
        };

    public:
        class ExecutorAdapter {

        public:
            ExecutorAdapter();

            explicit ExecutorAdapter(AsyncActorShell *shell);
            ~ExecutorAdapter();

            ExecutorAdapter(const ExecutorAdapter &) noexcept;
            ExecutorAdapter &operator=(const ExecutorAdapter &) noexcept;

            ExecutorAdapter(ExecutorAdapter &&) noexcept;
            ExecutorAdapter &operator=(ExecutorAdapter &&) noexcept;

            bool operator==(const ExecutorAdapter &rhs) const noexcept;

            [[nodiscard]] blocking_t query(blocking_t) const noexcept;
            [[nodiscard]] execution_context &query(context_t) const noexcept;

            [[nodiscard]] ExecutorAdapter require(blocking_t::never_t) const noexcept;
            [[nodiscard]] ExecutorAdapter require(blocking_t::possibly_t) const noexcept;

            template<class Func>
            void execute(Func &&func) const;

            [[nodiscard]] AsyncActorShell *GetActorShell() const;

        private:
            AsyncActorShell * shell_;
            bool enqueue_;
        };

        AsyncActorShell(GameWorld *world, const ExecutorID &id);
        ~AsyncActorShell() override;

        enum class ErrorCode {
            kIdentAllocateFailed,
            kOperationCanceled,
            kTimeout,
        };

        ExecutorAdapter get_executor();

        int64_t RegisterAsyncObject(AsyncObject *obj, uint32_t count = 1);
        AsyncObject *TakeAsyncObject(int64_t id, uint32_t sub = 1);

    protected:
        void HandleExecutable(Envelope &&evl) override;
        void Dispose() override;

    private:
        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, PendingNode> obj_map_;
    };

    template<class Func>
    void AsyncActorShell::ExecutorAdapter::execute(Func &&func) const {
        assert(shell_ != nullptr);
        if (!enqueue_ && shell_->RunInThread()) {
            std::invoke(func);
            return;
        }

        auto evl = Envelope::FromFunctor(absl::AnyInvocable<void()>(std::forward<Func>(func)));
        shell_->PushEnvelope(std::move(evl));
    }

    class ACTOR_API AsyncActorShellErrorCategory : public std::error_category {
    public:
        [[nodiscard]] constexpr const char *name() const noexcept override {
            return "AsyncActorShellErrorCategory";
        }

        [[nodiscard]] std::string message(int val) const override;

        static const std::error_category &category() noexcept {
            static AsyncActorShellErrorCategory _inst;
            return _inst;
        }
    };

    inline std::error_code make_error_code(AsyncActorShell::ErrorCode ec) noexcept {
        return { static_cast<int>(ec), AsyncActorShellErrorCategory::category() };
    }
}

template<>
struct std::is_error_code_enum<uranus::actor::async::AsyncActorShell::ErrorCode> : true_type {};