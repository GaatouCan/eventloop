#pragma once

#include "actor/AbstractActorShell.h"
#include "actor/Envelope.h"

#include <absl/container/flat_hash_map.h>
#include <asio/execution_context.hpp>
#include <asio/execution/blocking.hpp>
#include <asio/execution/context.hpp>

#include <common/IdentAllocator.h>


namespace uranus::actor::async {

    using std::error_code;

    enum class AsyncErrorCode {
        kIdentAllocateFailed = 1,
        kOperationCanceled,
        kShellShutdown,
        kTimeout,
    };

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

    inline error_code make_error_code(AsyncErrorCode ec) noexcept {
        return { static_cast<int>(ec), AsyncActorShellErrorCategory::category() };
    }
}

template<>
struct std::is_error_code_enum<uranus::actor::async::AsyncErrorCode> : true_type {};

namespace uranus::actor::async {

    using absl::flat_hash_map;
    using asio::execution_context;
    using asio::execution::blocking_t;
    using asio::execution::context_t;
    using std::weak_ptr;

    namespace detail {
        class ACTOR_API AsyncOperate {

        public:
            AsyncOperate();
            virtual ~AsyncOperate();

            DISABLE_COPY_MOVE(AsyncOperate);

            virtual void Cancel(error_code ec = AsyncErrorCode::kOperationCanceled) = 0;
        };
    }

    class ACTOR_API AsyncActorShell : public AbstractActorShell, public execution_context {

    public:
        class ExecutorAdapter {

        public:
            ExecutorAdapter();

            explicit ExecutorAdapter(const shared_ptr<AsyncActorShell> &shell);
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
            weak_ptr<AsyncActorShell> shell_;
            bool enqueue_;
        };

        explicit AsyncActorShell(GameWorld *world);
        ~AsyncActorShell() override;

        ExecutorAdapter get_executor();

        template<class Operate, class ... Args>
        requires std::derived_from<Operate, detail::AsyncOperate>
        int64_t CreateOpearte(Args &&... args);

        detail::AsyncOperate *FindOpearte(int64_t id);

        void ReleaseOpearte(int64_t id);

    protected:
        void HandleExecutable(Envelope &&evl) override;
        void Dispose() override;

    private:
        IdentAllocator<int64_t, false> id_alloc_;
        flat_hash_map<int64_t, unique_ptr<detail::AsyncOperate>> oper_map_;
    };

    template<class Func>
    void AsyncActorShell::ExecutorAdapter::execute(Func &&func) const {
        const auto shell = shell_.lock();
        if (shell == nullptr)
            return;

        if (!enqueue_ && shell->RunInThread()) {
            std::invoke(func);
            return;
        }

        shell->PushRunnable(Runnable(std::forward<Func>(func)));
    }

    template<class Operate, class ... Args>
    requires std::derived_from<Operate, detail::AsyncOperate>
    int64_t AsyncActorShell::CreateOpearte(Args &&...args) {
        if (this->IsTerminated())
            return -1;

        auto op = make_unique<Operate>(std::forward<Args>(args)...);
        auto *ptr = op.get();

        const auto id = id_alloc_.AcquireID();
        const auto [_, res] = oper_map_.try_emplace(id, std::move(op));

        return res ? id : -1;
    }
}
