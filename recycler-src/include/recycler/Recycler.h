#pragma once

#include "RecyclerHandle.h"

#include <common/noncopy.h>
#include <common/ConcurrentQueue.h>

#include <stack>
#include <vector>
#include <shared_mutex>
#include <absl/container/flat_hash_map.h>

namespace uranus::recycler {

    using std::unique_ptr;
    using std::make_unique;
    using std::vector;
    using std::stack;
    using std::shared_mutex;
    using std::unique_lock;
    using std::shared_lock;
    using absl::flat_hash_map;

    // template<class T>
    // requires std::derived_from<T, Recyclable>
    // class Recycler : public BaseRecycler {
    //
    // public:
    //     RecyclableUnique<T> AcquireUnique();
    //     RecyclableShared<T> AcquireShared();
    // };
    //
    // template<class T>
    // requires std::derived_from<T, Recyclable>
    // RecyclableUnique<T> Recycler<T>::AcquireUnique() {
    //     auto *raw = this->Acquire();
    //     auto *ptr = static_cast<T *>(raw);
    //     assert(dynamic_cast<T *>(raw) != nullptr);
    //     assert(dynamic_cast<T *>(raw) == ptr);
    //     return { ptr, detail::RecyclableDeleter{} };
    // }
    //
    // template<class T>
    // requires std::derived_from<T, Recyclable>
    // RecyclableShared<T> Recycler<T>::AcquireShared() {
    //     auto *raw = this->Acquire();
    //     auto *ptr = static_cast<T *>(raw);
    //     assert(dynamic_cast<T *>(raw) != nullptr);
    //     assert(dynamic_cast<T *>(raw) == ptr);
    //     return { ptr, detail::RecyclableDeleter{} };
    // }

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler;

    template<class U>
    class RecyclerHandle;

    namespace detail {

        template<class T>
        requires std::derived_from<T, Recyclable>
        struct ElementDeleter final {
            constexpr void operator()(const T *ptr) const noexcept {
                delete ptr;
            }
        };

        template<class T>
        requires std::derived_from<T, Recyclable>
        using RecyclerElement = unique_ptr<Recyclable, ElementDeleter<T> >;

        template<class T>
        requires std::derived_from<T, Recyclable>
        class ThreadLocalData final {

            template<class U>
            requires std::derived_from<U, Recyclable>
            friend class Recycler;

        public:
            ThreadLocalData() = delete;

            explicit ThreadLocalData(Recycler<T> *ptr);
            ~ThreadLocalData();

            DISABLE_COPY_MOVE(ThreadLocalData)

            static ThreadLocalData &Instance(Recycler<T> *recycler);

        private:
            Recycler<T> *const recycler_;
            stack<RecyclerElement<T>, vector<RecyclerElement<T>>> stack_;
            ThreadID tid_;
            int64_t usage_;
        };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler {

        template<class U>
        friend class RecyclerHandle;

        template<class U>
        requires std::derived_from<U, Recyclable>
        friend class detail::ThreadLocalData;

        using QueueType = moodycamel::ConcurrentQueue<detail::RecyclerElement<T>>;

    protected:
        Recycler();
        virtual ~Recycler();

    public:
        using Type = kClearType<T>;

        DISABLE_COPY_MOVE(Recycler);

        template<class U>
        explicit Recycler(const Recycler<U> &) = delete;

        template<class U>
        Recycler &operator=(const Recycler<U> &) = delete;

        template<class U>
        explicit Recycler(Recycler<U> &&) noexcept = delete;

        template<class U>
        Recycler &operator=(Recycler<U> &&) noexcept = delete;


        Type *Acquire();
        RecyclableUnique<Type> AcquireUnique();
        RecyclableShared<Type> AcquireShared();

        void Recycle(ThreadID tid, Type *ptr);

    protected:
        [[nodiscard]] virtual Type *Create(RecyclerHandle<Type> &&handle) const = 0;

    private:
        void InsertWeakQueue(ThreadID tid);
        void EraseWeakQueue(ThreadID tid);

        [[nodiscard]] QueueType *GetWeakQueue(ThreadID id) const;

        bool TryEnqueueWeak(ThreadID tid, detail::RecyclerElement<T> &&elem);

    private:
        mutable shared_mutex mutex_;
        flat_hash_map<ThreadID, unique_ptr<QueueType>> weak_queue_;

        size_t min_capacity_;
    };
}

#include "internal/RecyclerHandle.inl"

namespace uranus::recycler {
    namespace detail {
        template<class T>
        requires std::derived_from<T, Recyclable>
        ThreadLocalData<T>::ThreadLocalData(Recycler<T> *ptr)
            : recycler_(ptr),
              usage_(0) {
            for (auto idx = recycler_->min_capacity_; idx > 0; --idx) {
                auto *elem = recycler_->Create(RecyclerHandle(recycler_));
                stack_.push({ elem, ElementDeleter<T>{} });
            }

            recycler_->InsertWeakQueue(tid_);
        }

        template<class T>
        requires std::derived_from<T, Recyclable>
        ThreadLocalData<T>::~ThreadLocalData() {
            if (recycler_ != nullptr) {
                recycler_->EraseWeakQueue(tid_);
            }
        }

        template<class T>
        requires std::derived_from<T, Recyclable>
        ThreadLocalData<T> &ThreadLocalData<T>::Instance(Recycler<T> *recycler) {
            thread_local ThreadLocalData inst(recycler);
            return inst;
        }
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::Recycler() {
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::~Recycler() {
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::Type *Recycler<T>::Acquire() {
        auto &data = detail::ThreadLocalData<Type>::Instance(this);
        if (data.stack_.empty()) {
            if (auto *weak = GetWeakQueue(data.tid_); weak != nullptr && weak->size_approx() > 0) {
                vector<detail::RecyclerElement<Type>> bulk(16);

                while (true) {
                    size_t num = weak->try_dequeue_bulk(bulk.data(), 16);

                    if (num == 0)
                        break;

                    while (num-- > 0) {
                        data.stack_.push(std::move(bulk[num]));
                    }
                }
            }
        }

        if (!data.stack_.empty()) {
            auto *elem = data.stack_.top().release();
            data.stack_.pop();

            ++data.usage_;
            elem->Initial();

            return elem;
        }

        auto *elem = this->Create(RecyclerHandle(this));

        ++data.usage_;
        elem->Initial();

        return elem;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableUnique<typename Recycler<T>::Type> Recycler<T>::AcquireUnique() {
        return { this->Acquire(), detail::RecyclableDeleter<Type>{} };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableShared<typename Recycler<T>::Type> Recycler<T>::AcquireShared() {
        return { this->Acquire(), detail::RecyclableDeleter<Type>{} };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::Recycle(const ThreadID tid, Type *ptr) {
        if (ptr == nullptr)
            return;

        detail::RecyclerElement<Type> elem{ ptr, detail::ElementDeleter<T>{} };

        if (tid == std::this_thread::get_id()) {
            auto &data = detail::ThreadLocalData<Type>::Instance(this);
            data.stack_.push(std::move(elem));
            --data.usage_;
            return;
        }

        if (this->TryEnqueueWeak(tid, std::move(elem))) {
            return;
        }
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::InsertWeakQueue(ThreadID tid) {
        unique_lock lock(mutex_);
        weak_queue_[tid] = make_unique<QueueType>();
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::EraseWeakQueue(ThreadID tid) {
        unique_lock lock(mutex_);
        weak_queue_.erase(tid);
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::QueueType *Recycler<T>::GetWeakQueue(ThreadID id) const {
        shared_lock lock(mutex_);
        const auto it = weak_queue_.find(id);
        return it != weak_queue_.end() ? it->second.get() : nullptr;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    bool Recycler<T>::TryEnqueueWeak(ThreadID tid, detail::RecyclerElement<T> &&elem) {
        shared_lock lock(mutex_);
        if (const auto it = weak_queue_.find(tid); it != weak_queue_.end()) {
            it->second->enqueue(std::move(elem));
            return true;
        }
        return false;
    }
}
