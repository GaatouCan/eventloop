#pragma once

#include "common/BaseRecycler.h"
#include "common/Recyclable.h"

#include <common/ConcurrentQueue.h>
#include <common/noncopy.h>

#include <shared_mutex>
#include <stack>
#include <vector>
#include <absl/container/flat_hash_map.h>


namespace uranus::common {

    using std::unique_ptr;
    using std::make_unique;
    using std::vector;
    using std::shared_mutex;
    using std::unique_lock;
    using std::shared_lock;
    using std::atomic_flag;
    using absl::flat_hash_map;
    using ThreadID = std::thread::id;

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler;

    namespace detail {
        template<class T>
        requires std::derived_from<T, Recyclable>
        using RecyclerElement = unique_ptr<T, ElementDeleter<T>>;

        template<class T>
        requires std::derived_from<T, Recyclable>
        struct ThreadLocalData final {
            using Type = kClearType<T>;

            Recycler<Type> *const recycler;
            std::stack<RecyclerElement<Type>, vector<RecyclerElement<Type>>> element;
            std::thread::id tid;
            int64_t usage;

            ThreadLocalData() = delete;

            explicit ThreadLocalData(Recycler<Type> *ptr);
            ~ThreadLocalData();

            DISABLE_COPY_MOVE(ThreadLocalData)

            static ThreadLocalData &instance(Recycler<Type> *recycler);
        };
    }

    template<class T>
    class RecyclerHandle final {

    public:
        RecyclerHandle() = delete;

        explicit RecyclerHandle(BaseRecycler *recycler);

        RecyclerHandle(const RecyclerHandle &rhs);
        RecyclerHandle(RecyclerHandle &&rhs) noexcept;

        RecyclerHandle &operator=(const RecyclerHandle &) = delete;
        RecyclerHandle &operator=(RecyclerHandle &&) noexcept = delete;

        void initial();
        void recycle(T *ptr);

    private:
        BaseRecycler * const owner_;
        const ThreadID tid_;
        atomic_flag flag_;
    };

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler : public BaseRecycler {

        template<class U>
        friend class RecyclerHandle;

        template<class U>
        requires std::derived_from<U, Recyclable>
        friend struct detail::ThreadLocalData;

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

        void setHalfCollect(int num);
        void setFullCollect(int num);
        void setMinimumCapacity(int num);
        void setCollectThreshold(double threshold);
        void setCollectRate(double rate);

        Type *acquire();
        RecyclableUnique<Type> acquireUnique();
        RecyclableShared<Type> acquireShared();

        void recycle(ThreadID tid, Type *ptr);
        void shrink();

    protected:
        [[nodiscard]] virtual Type *create(RecyclerHandle<Type> &&handle) const = 0;

    private:
        using ElementType = detail::RecyclerElement<Type>;
        using QueueType = moodycamel::ConcurrentQueue<ElementType>;

        void insertThread(ThreadID tid);
        void removeThread(ThreadID tid);

        [[nodiscard]] QueueType *getThreadQueue(ThreadID id) const;

        bool tryEnqueue(ThreadID tid, ElementType &&elem);

    private:
        mutable shared_mutex mutex_;
        flat_hash_map<ThreadID, unique_ptr<QueueType>> weak_queue_;

        size_t halfCollect_;
        size_t fullCollect_;
        size_t minCapacity_;
        double collectThreshold_;
        double collectRate_;
    };

    namespace detail {
        template<class T>
        requires std::derived_from<T, Recyclable>
        ThreadLocalData<T>::ThreadLocalData(Recycler<Type> *ptr)
            : recycler(ptr),
              tid(std::this_thread::get_id()),
              usage(0) {
            for (auto idx = recycler->minCapacity_; idx > 0; --idx) {
                auto *elem = recycler->create(RecyclerHandle<Type>(recycler));
                element.push({ elem, ElementDeleter<T>{} });
            }

            recycler->insertThread(tid);
        }

        template<class T>
        requires std::derived_from<T, Recyclable>
        ThreadLocalData<T>::~ThreadLocalData() {
            if (recycler != nullptr) {
                recycler->removeThread(tid);
            }
        }

        template<class T>
        requires std::derived_from<T, Recyclable>
        ThreadLocalData<T> &ThreadLocalData<T>::instance(Recycler<Type> *recycler) {
            thread_local ThreadLocalData inst(recycler);
            return inst;
        }
    }

    template<class T>
    RecyclerHandle<T>::RecyclerHandle(BaseRecycler *recycler)
        : owner_(recycler),
          tid_(std::this_thread::get_id()) {
        static_assert(std::derived_from<T, Recyclable>);
    }

    template<class T>
    RecyclerHandle<T>::RecyclerHandle(const RecyclerHandle &rhs)
        : owner_(rhs.owner_),
          tid_(rhs.tid_) {
    }

    template<class T>
    RecyclerHandle<T>::RecyclerHandle(RecyclerHandle &&rhs) noexcept
        : owner_(rhs.owner_),
          tid_(rhs.tid_) {

    }

    template<class T>
    void RecyclerHandle<T>::initial() {
        flag_.clear(std::memory_order_release);
    }

    template<class T>
    void RecyclerHandle<T>::recycle(T *ptr) {
        if (flag_.test_and_set(std::memory_order_acq_rel))
            return;

        if (owner_ != nullptr) {
            static_cast<Recycler<T> *>(owner_)->recycle(tid_, ptr);
            return;
        }

        delete ptr;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::Recycler()
        : halfCollect_(kRecyclerHalfCollect),
          fullCollect_(kRecyclerFullCollect),
          minCapacity_(kRecyclerMinimumCapacity),
          collectThreshold_(kRecyclerCollectThreshold),
          collectRate_(kRecyclerCollectRate) {

    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::~Recycler() {
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::setHalfCollect(const int num) {
        halfCollect_ = num;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::setFullCollect(const int num) {
        fullCollect_ = num;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::setMinimumCapacity(const int num) {
        minCapacity_ = num;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::setCollectThreshold(const double threshold) {
        collectThreshold_ = threshold;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::setCollectRate(const double rate) {
        collectRate_ = rate;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::Type *Recycler<T>::acquire() {
        auto &data = detail::ThreadLocalData<Type>::instance(this);
        if (data.element.empty()) {
            if (auto *weak = this->getThreadQueue(data.tid); weak != nullptr && weak->size_approx() > 0) {
                vector<detail::RecyclerElement<Type>> bulk(16);

                while (true) {
                    size_t num = weak->try_dequeue_bulk(bulk.data(), 16);

                    if (num == 0)
                        break;

                    data.usage -= static_cast<int64_t>(num);

                    while (num-- > 0) {
                        data.element.push(std::move(bulk[num]));
                    }
                }
            }
        }

        if (!data.element.empty()) {
            auto *elem = data.element.top().release();
            data.element.pop();

            ++data.usage;
            elem->initial();

            return elem;
        }

        auto *elem = this->create(RecyclerHandle<Type>(this));

        ++data.usage;
        elem->initial();

        return elem;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableUnique<typename Recycler<T>::Type> Recycler<T>::acquireUnique() {
        return RecyclableUnique<Type>{ this->acquire(), detail::RecyclableDeleter<Type>{} };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableShared<typename Recycler<T>::Type> Recycler<T>::acquireShared() {
        return RecyclableShared<Type>{ this->acquire(), detail::RecyclableDeleter<Type>{} };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::recycle(const ThreadID tid, Type *ptr) {
        if (ptr == nullptr)
            return;

        ElementType elem{ ptr, detail::ElementDeleter<T>{} };

        if (tid == std::this_thread::get_id()) {
            auto &data = detail::ThreadLocalData<Type>::instance(this);
            data.element.push(std::move(elem));
            --data.usage;
            return;
        }

        [[maybe_unused]] const auto ret = this->tryEnqueue(tid, std::move(elem));
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::shrink() {
        auto &data = detail::ThreadLocalData<Type>::instance(this);

        const size_t idle  = data.element.size();
        const size_t total = data.usage + idle;

        if (idle < halfCollect_)
            return;

        if (const double usage_rate = (static_cast<double>(data.usage) / static_cast<double>(total));
            idle < fullCollect_ && usage_rate > collectThreshold_
        ) {
            return;
        }

        auto num = static_cast<size_t>(std::floor(static_cast<float>(total) * collectRate_));

        if (total - num < minCapacity_)
            num = total - minCapacity_;

        if (num <= 0)
            return;

        while (num-- > 0 && !data.element.empty()) {
            data.element.pop();
        }
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::insertThread(ThreadID tid) {
        unique_lock lock{mutex_};
        weak_queue_[tid] = make_unique<QueueType>();
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::removeThread(ThreadID tid) {
        unique_lock lock{mutex_};
        weak_queue_.erase(tid);
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::QueueType *Recycler<T>::getThreadQueue(ThreadID id) const {
        shared_lock lock{mutex_};
        const auto it = weak_queue_.find(id);
        return it != weak_queue_.end() ? it->second.get() : nullptr;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    bool Recycler<T>::tryEnqueue(ThreadID tid, ElementType &&elem) {
        shared_lock lock{mutex_};
        if (const auto it = weak_queue_.find(tid); it != weak_queue_.end()) {
            it->second->enqueue(std::move(elem));
            return true;
        }
        return false;
    }
}
