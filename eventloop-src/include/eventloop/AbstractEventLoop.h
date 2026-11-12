#pragma once

#include "eventloop.export.h"

#include "AbstractExecutor.h"
#include "EventLoop.h"

#include <common/IdentAllocator.h>
#include <common/IdentFactory.h>

#include <shared_mutex>
#include <vector>

#include <absl/container/flat_hash_map.h>
#include <spdlog/spdlog.h>


namespace uranus::eventloop {

    using std::shared_mutex;
    using std::unique_lock;
    using std::lock_guard;
    using std::shared_lock;
    using std::vector;
    using absl::flat_hash_map;

    using common::IdentAllocator;
    using common::IdentFactory;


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

        [[nodiscard]] shared_ptr<ExecutorType> find(const ExecutorID &id);

    protected:
        virtual void emplace(const shared_ptr<ExecutorType> &exec);

        virtual void remove(const ExecutorID &id);
        virtual void remove(ExecutorType *exec);
        virtual void remove(const shared_ptr<ExecutorType> &exec);

    private:
        const int32_t id_;
        IdentAllocator<int32_t, true> idAlloc_;

    protected:
        // 保护注册表及其强引用，持锁期间不能调用派生类清理逻辑。
        mutable shared_mutex execMutex_;
        flat_hash_map<ExecutorID, shared_ptr<ExecutorType>> execMap_;
    };

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::AbstractEventLoop()
        : id_(detail::EventLoopIdentFactory::instance()->acquireID()),
          idAlloc_(1) {
        static_assert(std::derived_from<ExecutorType, Executor<ExecutableType>>);
        SPDLOG_INFO("EventLoop[{:p}] created", static_cast<const void *>(this));
    }

    template<ExecutorType Ex>
    AbstractEventLoop<Ex>::~AbstractEventLoop() {
        SPDLOG_INFO("EventLoop[{:p}] destroyed", static_cast<const void *>(this));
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

        SPDLOG_INFO("EventLoop[{:p}] create executor[{:p}]", static_cast<const void *>(this), static_cast<const void *>(exec.get()));
        return exec;
    }

    template<ExecutorType Exec>
    shared_ptr<typename AbstractEventLoop<Exec>::ExecutorType> AbstractEventLoop<Exec>::find(const ExecutorID &id) {
        // 在共享锁内查找并复制强引用，保证解锁后执行器仍然存活。
        shared_lock lock{execMutex_};
        const auto it = execMap_.find(id);
        if (it == execMap_.end()) {
            return nullptr;
        }
        return it->second;
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::emplace(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        lock_guard lock{execMutex_};
        execMap_.insert_or_assign(exec->id(), exec);
    }

    template<ExecutorType Ex>
    void AbstractEventLoop<Ex>::remove(const shared_ptr<ExecutorType> &exec) {
        if (exec == nullptr)
            return;

        const ExecutorID id = exec->id();
        size_t count = 0;

        {
            // 先在锁内注销，再释放锁执行清理，避免清理回调重入注册表时死锁。
            lock_guard lock{execMutex_};
            count = execMap_.erase(id);
        }

        // 只有实际移除成功的线程负责清理，避免重复注销导致重复清理。
        if (count > 0) {
            SPDLOG_INFO("EventLoop[{:p}] remove executor[{:p}]", static_cast<const void *>(this), static_cast<const void *>(exec.get()));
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
            // 注销前先取得强引用，保证释放注册表锁后对象仍然存活。
            lock_guard lock{execMutex_};
            const auto it = execMap_.find(id);
            if (it != execMap_.end()) {
                ptr = it->second;
                execMap_.erase(it);
            }
        }

        if (ptr != nullptr) {
            SPDLOG_INFO("EventLoop[{:p}] remove executor[{:p}]", static_cast<const void *>(this), static_cast<const void *>(ptr.get()));
            ptr->dispose();
        }
    }
}
