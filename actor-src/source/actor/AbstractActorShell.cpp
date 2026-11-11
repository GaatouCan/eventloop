#include "actor/AbstractActorShell.h"
#include "actor/BaseActor.h"
#include "actor/GameWorld.h"

#include <asio/awaitable.hpp>
#include <spdlog/spdlog.h>

namespace uranus::actor {
    using std::memory_order_relaxed;
    using std::memory_order_acquire;
    using std::memory_order_release;
    using std::memory_order_acq_rel;
    using asio::awaitable;

    constexpr static auto kActorShellMailboxCapacity = 1024;
    constexpr static auto kActorShellBulkSize = 16;

    AbstractActorShell::AbstractActorShell(GameWorld *world)
        : state_(State::kCreated),
          world_(world),
          strand_(world->getActorStrand()),
          mailbox_(strand_, kActorShellMailboxCapacity) {
    }

    AbstractActorShell::~AbstractActorShell() {
    }

    bool AbstractActorShell::isInitial() const {
        return state_.load(memory_order_relaxed) == State::kInitial;
    }

    bool AbstractActorShell::isRunning() const {
        const auto state = state_.load(memory_order_relaxed);
        return state == State::kRunning || state == State::kStarting;
    }

    bool AbstractActorShell::isTerminated() const {
        return state_.load(memory_order_relaxed) == State::kTerminated;
    }

    void AbstractActorShell::setActor(ActorHandle &&handle) {
        handle_ = std::move(handle);
    }

    void AbstractActorShell::start() {
        if (auto expected = State::kInitial; !state_.compare_exchange_strong(
            expected,
            State::kStarting,
            memory_order_relaxed,
            memory_order_relaxed
        )) {
            return;
        }

        assert(pipeline_ != nullptr);
        assert(handle_ != nullptr);

        try {
            pipeline_->fireShellActive();
            co_spawn(strand_, [self = std::dynamic_pointer_cast<AbstractActorShell>(shared_from_this())] mutable -> awaitable<void> {
                co_await self->process();
            }, detached);
        } catch (std::exception &e) {
            SPDLOG_ERROR("Actor pipeline caught exception: {}", e.what());
            shutdown();
        }
    }

    void AbstractActorShell::shutdown() {
        if (state_.load(memory_order_acquire) == State::kTerminated)
            return;

        if (auto expected = State::kRunning; state_.compare_exchange_strong(expected, State::kStopping, memory_order_acq_rel)) {
            SPDLOG_INFO("Actor shutting down");
        }

        asio::post(strand_, [self = std::dynamic_pointer_cast<AbstractActorShell>(shared_from_this())] {
            self->terminate();
        });
    }

    void AbstractActorShell::terminate() {
        const auto prev = state_.exchange(State::kTerminated, memory_order_acq_rel);
        if (prev == State::kTerminated) {
            return;
        }

        mailbox_.cancel();
        mailbox_.close();

        if (prev == State::kRunning || prev == State::kStopping)
            return;

        try {
            pipeline_->fireShellInactive();
        } catch (std::exception &e) {
            SPDLOG_ERROR("Run pipeline terminated failed: {}", e.what());
        } catch (...) {
            SPDLOG_CRITICAL("Run pipeline terminated caught unknown exception");
        }
    }

    GameWorld *AbstractActorShell::getWorld() const {
        return world_;
    }

    ServerModule *AbstractActorShell::getModule(const string &name) const {
        return world_->getModule(name);
    }

    BaseActor *AbstractActorShell::getActor() const {
        return handle_.get();
    }

    ActorShellPipeline *AbstractActorShell::pipeline() const {
        return pipeline_.get();
    }

    any_io_executor AbstractActorShell::executor() const {
        return strand_;
    }

    void AbstractActorShell::pushEnvelope(Envelope &&evl) {
        if (!isRunning())
            return;

        if (!mailbox_.try_send(std::error_code{}, std::move(evl))) {
            SPDLOG_WARN("Can not push into mailbox");
        }
    }

    void AbstractActorShell::sendPackage(const int flag, const int64_t target, PackageUnique &&pkg) {
        pipeline_->sendPackage(flag, target, std::move(pkg));
    }

    void AbstractActorShell::sendRequest(const int flag, const int64_t target, const int64_t sess, PackageUnique &&pkg) {
        pipeline_->sendRequest(flag, target, sess, std::move(pkg));
    }

    void AbstractActorShell::sendResponse(const int flag, const int64_t target, const int64_t sess, PackageUnique &&pkg) {
        pipeline_->sendResponse(flag, target, sess, std::move(pkg));
    }

    awaitable<void> AbstractActorShell::process() {
        if (auto expected = State::kStarting; !state_.compare_exchange_strong(
            expected,
            State::kRunning,
            memory_order_relaxed,
            memory_order_relaxed
        )) {
            co_return;
        }

        try {
            while (state_.load(memory_order_acquire) != State::kTerminated && mailbox_.is_open()) {
                {
                    auto [ec, evl] = co_await mailbox_.async_receive();

                    if (state_.load(memory_order_acquire) == State::kTerminated)
                        break;

                    if (ec == asio::error::operation_aborted || ec == asio::experimental::error::channel_closed) {
                        break;
                    }

                    if (ec) {
                        try {
                            pipeline_->fireErrorCode(ec);
                        } catch (std::exception &e) {
                            SPDLOG_ERROR("Actor pipeline caught exception: {}", e.what());
                        } catch (...) {
                            SPDLOG_CRITICAL("Actor pipeline caught unknown exception");
                        }
                        break;
                    }

                    if (state_.load(memory_order_acquire) == State::kRunning) {
                        try {
                            pipeline_->fireEnvelope(std::move(evl));
                        } catch (std::exception &e) {
                            pipeline_->fireException(e);
                        } catch (...) {
                            SPDLOG_CRITICAL("Actor pipeline caught unknown exception");
                        }
                    }
                }

                bool stop = false;

                for (size_t count = 1; count < kActorShellBulkSize; ++count) {
                    mailbox_.try_receive([&](std::error_code ec, Envelope &&evl) {
                        if (state_.load(memory_order_acquire) == State::kTerminated) {
                            stop = true;
                            return;
                        }

                        if (ec == asio::error::operation_aborted || ec == asio::experimental::error::channel_closed) {
                            stop = true;
                            return;
                        }

                        if (ec) {
                            try {
                                pipeline_->fireErrorCode(ec);
                            } catch (std::exception &e) {
                                SPDLOG_ERROR("Actor pipeline caught exception: {}", e.what());
                            } catch (...) {
                                SPDLOG_CRITICAL("Actor pipeline caught unknown exception");
                            }
                            stop = true;
                            return;
                        }

                        if (state_.load(memory_order_acquire) == State::kRunning) {
                            try {
                                pipeline_->fireEnvelope(std::move(evl));
                            } catch (std::exception &e) {
                                pipeline_->fireException(e);
                            } catch (...) {
                                SPDLOG_CRITICAL("Actor pipeline caught unknown exception");
                            }
                        }
                    });
                    if (stop)
                        break;
                } // for (size_t count = 1; count < kActorShellBulkSize; ++count)
                if (stop)
                    break;
            } // while (state_.load(memory_order_acquire) != State::kTerminated && mailbox_.is_open())
        } catch (const std::exception &e) {
            try {
                pipeline_->fireException(e);
            } catch (...) {
                SPDLOG_ERROR("Actor pipeline caught exception in catchException: {}", e.what());
            }
        }

        try {
            pipeline_->fireShellInactive();
        } catch (std::exception &e) {
            SPDLOG_ERROR("Run pipeline terminated failed: {}", e.what());
        } catch (...) {
            SPDLOG_CRITICAL("Run pipeline terminated caught unknown exception");
        }
    }
}
