#pragma once

#include "BaseRecycler.h"
#include "RecyclerHandle.h"
#include "Recyclable.h"

#include <common/ConcurrentQueue.h>
#include <common/noncopy.h>

#include <shared_mutex>
#include <stack>
#include <vector>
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
        using RecyclerElement = unique_ptr<T, ElementDeleter<T>>;

        template<class T>
        requires std::derived_from<T, Recyclable>
        class ThreadLocalData final {

            template<class U>
            requires std::derived_from<U, Recyclable>
            friend class Recycler;

            using Type = kClearType<T>;
            using RecyclerType = Recycler<Type>;
            using ElementType = RecyclerElement<Type>;

        public:
            ThreadLocalData() = delete;

            explicit ThreadLocalData(RecyclerType *ptr);
            ~ThreadLocalData();

            DISABLE_COPY_MOVE(ThreadLocalData)

            static ThreadLocalData &Instance(RecyclerType *recycler);

        private:
            RecyclerType *const recycler_;
            stack<ElementType, vector<ElementType>> stack_;
            ThreadID tid_;
            int64_t usage_;
        };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler : public BaseRecycler {

        template<class U>
        friend class RecyclerHandle;

        template<class U>
        requires std::derived_from<U, Recyclable>
        friend class detail::ThreadLocalData;

        static constexpr int    kRecyclerHalfCollect        = 256;
        static constexpr int    kRecyclerFullCollect        = 512;
        static constexpr float  kRecyclerCollectThreshold   = 0.3f;
        static constexpr float  kRecyclerCollectRate        = 0.5f;
        static constexpr int    kRecyclerMinimumCapacity    = 64;

    protected:
        Recycler();
        ~Recycler() override;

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

        void SetHalfCollect(int num);
        void SetFullCollect(int num);
        void SetMinimumCapacity(int num);
        void SetCollectThreshold(double threshold);
        void SetCollectRate(double rate);

        Type *Acquire();
        RecyclableUnique<Type> AcquireUnique();
        RecyclableShared<Type> AcquireShared();

        void Recycle(ThreadID tid, Type *ptr);
        void Shrink();

    protected:
        [[nodiscard]] virtual Type *Create(RecyclerHandle<Type> &&handle) const = 0;

    private:
        using ElementType = detail::RecyclerElement<Type>;
        using QueueType = moodycamel::ConcurrentQueue<ElementType>;

        void InsertWeakQueue(ThreadID tid);
        void EraseWeakQueue(ThreadID tid);

        [[nodiscard]] QueueType *GetWeakQueue(ThreadID id) const;

        bool TryEnqueueWeak(ThreadID tid, ElementType &&elem);

    private:
        mutable shared_mutex mutex_;
        flat_hash_map<ThreadID, unique_ptr<QueueType>> weak_queue_;

        size_t half_collect_;
        size_t full_collect_;
        size_t min_capacity_;
        double collect_threshold_;
        double collect_rate_;
    };
}

#include "internal/RecyclerHandle.inl"

namespace uranus::recycler {
    namespace detail {
        template<class T>
        requires std::derived_from<T, Recyclable>
        ThreadLocalData<T>::ThreadLocalData(RecyclerType *ptr)
            : recycler_(ptr),
              usage_(0) {
            for (auto idx = recycler_->min_capacity_; idx > 0; --idx) {
                auto *elem = recycler_->Create(RecyclerHandle<Type>(recycler_));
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
        ThreadLocalData<T> &ThreadLocalData<T>::Instance(RecyclerType *recycler) {
            thread_local ThreadLocalData inst(recycler);
            return inst;
        }
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::Recycler()
        : half_collect_(kRecyclerHalfCollect),
          full_collect_(kRecyclerFullCollect),
          min_capacity_(kRecyclerMinimumCapacity),
          collect_threshold_(kRecyclerCollectThreshold),
          collect_rate_(kRecyclerCollectRate) {

    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::~Recycler() {
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::SetHalfCollect(const int num) {
        half_collect_ = num;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::SetFullCollect(const int num) {
        full_collect_ = num;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::SetMinimumCapacity(const int num) {
        min_capacity_ = num;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::SetCollectThreshold(const double threshold) {
        collect_threshold_ = threshold;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::SetCollectRate(const double rate) {
        collect_rate_ = rate;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::Type *Recycler<T>::Acquire() {
        auto &data = detail::ThreadLocalData<Type>::Instance(this);
        if (data.stack_.empty()) {
            if (auto *weak = this->GetWeakQueue(data.tid_); weak != nullptr && weak->size_approx() > 0) {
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

        auto *elem = this->Create(RecyclerHandle<Type>(this));

        ++data.usage_;
        elem->Initial();

        return elem;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableUnique<typename Recycler<T>::Type> Recycler<T>::AcquireUnique() {
        return RecyclableUnique<Type>{ this->Acquire(), detail::RecyclableDeleter<Type>{} };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableShared<typename Recycler<T>::Type> Recycler<T>::AcquireShared() {
        return RecyclableShared<Type>{ this->Acquire(), detail::RecyclableDeleter<Type>{} };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::Recycle(const ThreadID tid, Type *ptr) {
        if (ptr == nullptr)
            return;

        ElementType elem{ ptr, detail::ElementDeleter<T>{} };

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
    void Recycler<T>::Shrink() {
        auto &data = detail::ThreadLocalData<Type>::Instance(this);

        const size_t idle  = data.stack_.size();
        const size_t total = data.usage_ + idle;

        if (idle < half_collect_)
            return;

        if (const double usage_rate = (static_cast<double>(data.usage_) / static_cast<double>(total));
            idle < full_collect_ && usage_rate > collect_threshold_
        ) {
            return;
        }

        auto num = static_cast<size_t>(std::floor(static_cast<float>(total) * collect_rate_));

        if (total - num < min_capacity_)
            num = total - min_capacity_;

        if (num <= 0)
            return;

// #ifdef RECYCLER_SPDLOG_ACTIVE
//         SPDLOG_LOGGER_DEBUG(logger_, "Recycler[{}-{}] shrink, num: {}", id_, kThreadID, num);
// #endif

        while (num-- > 0 && !data.stack_.empty()) {
            data.stack_.pop();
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
    bool Recycler<T>::TryEnqueueWeak(ThreadID tid, ElementType &&elem) {
        shared_lock lock(mutex_);
        if (const auto it = weak_queue_.find(tid); it != weak_queue_.end()) {
            it->second->enqueue(std::move(elem));
            return true;
        }
        return false;
    }
}
