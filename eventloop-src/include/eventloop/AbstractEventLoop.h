#pragma once

#include "eventloop/eventloop.export.h"

#include "eventloop/AbstractExecutor.h"
#include "eventloop/EventLoop.h"

#include <shared_mutex>
#include <absl/container/flat_hash_map.h>
#include <common/IdentAllocator.h>
#include <common/IdentFactory.h>
#include <spdlog/spdlog.h>


namespace uranus::eventloop {

    using common::IdentAllocator;
    using common::IdentFactory;
    using std::shared_mutex;
    using std::lock_guard;
    using std::unique_lock;
    using std::shared_lock;
    using std::vector;
    using absl::flat_hash_map;

    namespace detail {
        class EVENTLOOP_API EventLoopIdentFactory final : public IdentFactory<int32_t> {

            EventLoopIdentFactory();
            ~EventLoopIdentFactory() override;

        public:
            static EventLoopIdentFactory *instance();
        };
    }

    template<ExecutorType Exec>
    class AbstractEventLoop : public virtual EventLoop<typename Exec::ExecutableType> {

    public:
        using ExecutorType = kClearType<Exec>;
        using ExecutableType = ExecutorType::ExecutableType;

        AbstractEventLoop();
        ~AbstractEventLoop() override;

        [[nodiscard]] int32_t id() const override;

        template<class LoopType, class T, class... Args>
        shared_ptr<kClearType<T>> buildExecutor(Args &&... args);

        [[nodiscard]] shared_ptr<ExecutorType> findExecutor(const ExecutorID &id) const;
        [[nodiscard]] shared_ptr<Executor<ExecutableType>> find(const ExecutorID &id) const override;

    protected:
        virtual void emplace(const shared_ptr<ExecutorType> &exec);

        virtual void remove(const ExecutorID &id);
        virtual void remove(ExecutorType *exec);
        virtual void remove(const shared_ptr<ExecutorType> &exec);

    private:
        const int32_t id_;
        IdentAllocator<int32_t, true> idAlloc_;

    protected:
        mutable shared_mutex execMutex_;
        flat_hash_map<ExecutorID, shared_ptr<ExecutorType>> executors_;
    };

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::AbstractEventLoop()
        : id_(detail::EventLoopIdentFactory::instance()->acquireID()),
          idAlloc_(1) {
        static_assert(std::derived_from<ExecutorType, Executor<ExecutableType>>);
        SPDLOG_INFO("EventLoop[{}] created", id_);
    }

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::~AbstractEventLoop() {
        SPDLOG_INFO("EventLoop[{}] destroyed", id_);
    }

    template<ExecutorType Exec>
    int32_t AbstractEventLoop<Exec>::id() const {
        return id_;
    }

    template<ExecutorType Ex>
    template<class LoopType, class T, class... Args>
    shared_ptr<kClearType<T>> AbstractEventLoop<Ex>::buildExecutor(Args &&...args) {
        static_assert(std::derived_from<kClearType<T>, ExecutorType>);
        static_assert(std::derived_from<LoopType, EventLoop<ExecutableType>>);

        const int32_t idx = idAlloc_.acquireID();
        const ExecutorID id(id_, idx);

        auto *self = dynamic_cast<LoopType *>(this);
        if (self == nullptr) {
            throw std::bad_cast();
        }

        // 创建后先由调用方持有，配置完成并显式启动后才注册到事件循环。
        auto exec = make_shared<kClearType<T>>(self, id, std::forward<Args>(args)...);
        SPDLOG_INFO("EventLoop[{}] create executor[{}]", id_, idx);
        
        return exec;
    }

    template<ExecutorType Exec>
    shared_ptr<typename AbstractEventLoop<Exec>::ExecutorType> AbstractEventLoop<Exec>::findExecutor(const ExecutorID &id) const {
        shared_lock lock{execMutex_};
        const auto it = executors_.find(id);
        if (it == executors_.end()) {
            return nullptr;
        }
        return it->second;
    }

    template<ExecutorType Exec>
    shared_ptr<Executor<typename AbstractEventLoop<Exec>::ExecutableType>> AbstractEventLoop<Exec>::find(const ExecutorID &id) const {
        return this->findExecutor(id);
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::emplace(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        lock_guard lock{execMutex_};
        executors_.insert_or_assign(exec->id(), exec);
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::remove(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        const ExecutorID id = exec->id();
        size_t count = 0;

        {
            lock_guard lock{execMutex_};
            count = executors_.erase(id);
        }
        
        if (count > 0) {
            SPDLOG_INFO("EventLoop[{}] remove executor[{}]", id_, id.index);
            exec->dispose();
        }
    }

    template<ExecutorType Exec>
    void AbstractEventLoop<Exec>::remove(ExecutorType *exec) {
        if (exec != nullptr) {
            this->remove(exec->id());
        }
    }

    template<ExecutorType Exec>
    void AbstractEventLoop<Exec>::remove(const ExecutorID &id) {
        shared_ptr<ExecutorType> ptr = nullptr;

        {
            lock_guard lock{execMutex_};
            const auto it = executors_.find(id);
            if (it != executors_.end()) {
                ptr = it->second;
                executors_.erase(it);
            }
        }

        if (ptr != nullptr) {
            SPDLOG_INFO("EventLoop[{}] remove executor[{}]", id_, id.index);
            ptr->dispose();
        }
    }
}
