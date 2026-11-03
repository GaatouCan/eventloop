#include "actor/coro/AsioExecutorAdapter.h"
#include "actor/coro/CoroutineActorShell.h"

#include <cassert>
#include <type_traits>
#include <asio/any_io_executor.hpp>

namespace uranus::actor::coro {
    static_assert(asio::execution::is_executor<AsioExecutorAdapter>::value);
    static_assert(std::is_convertible_v<AsioExecutorAdapter, asio::any_io_executor>);

    AsioExecutorAdapter::AsioExecutorAdapter()
        : shell_(nullptr),
          enqueue_(false) {
    }

    AsioExecutorAdapter::~AsioExecutorAdapter() {
    }

    AsioExecutorAdapter::AsioExecutorAdapter(CoroutineActorShell *shell)
        : shell_(shell),
          enqueue_(false) {
    }

    bool AsioExecutorAdapter::operator==(const AsioExecutorAdapter &rhs) const noexcept {
        return enqueue_ == rhs.enqueue_ && shell_ == rhs.shell_;
    }

    AsioExecutorAdapter::AsioExecutorAdapter(const AsioExecutorAdapter &rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
    }

    AsioExecutorAdapter &AsioExecutorAdapter::operator=(const AsioExecutorAdapter &rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    AsioExecutorAdapter::AsioExecutorAdapter(AsioExecutorAdapter &&rhs) noexcept
        : shell_(rhs.shell_),
          enqueue_(rhs.enqueue_) {
    }

    AsioExecutorAdapter &AsioExecutorAdapter::operator=(AsioExecutorAdapter &&rhs) noexcept {
        if (&rhs != this) {
            shell_ = rhs.shell_;
            enqueue_ = rhs.enqueue_;
        }
        return *this;
    }

    asio::execution::blocking_t AsioExecutorAdapter::query(asio::execution::blocking_t) const noexcept {
        if (enqueue_)
            return asio::execution::blocking.never;
        return asio::execution::blocking.possibly;
    }

    asio::execution_context &AsioExecutorAdapter::query(asio::execution::context_t) const noexcept {
        assert(shell_ != nullptr);
        return shell_->get_execution_context();
    }

    AsioExecutorAdapter AsioExecutorAdapter::require(asio::execution::blocking_t::never_t) const noexcept {
        auto result = *this;
        result.enqueue_ = true;
        return result;
    }

    AsioExecutorAdapter AsioExecutorAdapter::require(asio::execution::blocking_t::possibly_t) const noexcept {
        auto result = *this;
        result.enqueue_ = false;
        return result;
    }

    CoroutineActorShell *AsioExecutorAdapter::GetActorShell() const {
        return shell_;
    }
}
