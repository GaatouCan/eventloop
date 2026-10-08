#pragma once

#include "noncopy.h"
#include "Recyclable.h"
#include "internal/ConcurrentQueue.h"

#include <shared_mutex>
#include <stack>
#include <vector>

#include <absl/container/flat_hash_map.h>


namespace uranus {

    using std::vector;
    using std::stack;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::atomic_flag;
    using moodycamel::ConcurrentQueue;
    using absl::flat_hash_map;
    using ThreadID = std::thread::id;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class T>
    class Recycler {

        static constexpr int    kRecyclerHalfCollect        = 256;
        static constexpr int    kRecyclerFullCollect        = 512;
        static constexpr float  kRecyclerCollectThreshold   = 0.3f;
        static constexpr float  kRecyclerCollectRate        = 0.5f;
        static constexpr int    kRecyclerMinimumCapacity    = 64;

    public:
        using Type = kClearType<T>;

        struct RecyclerDeleter final {
            constexpr void operator()(Type *ptr) const noexcept;
        };

        struct RecyclerHandle final {

            Recycler * const owner;
            const ThreadID tid;
            atomic_flag flag;

            RecyclerHandle() = delete;

            explicit RecyclerHandle(Recycler *ptr);

            RecyclerHandle(const RecyclerHandle &rhs);
            RecyclerHandle &operator=(const RecyclerHandle &rhs) = delete;

            DISABLE_MOVE(RecyclerHandle)

            void OnAcquire();
            void OnRecycle(Type *ptr);
        };

        using TypeUnique = std::unique_ptr<T, RecyclerDeleter>;
        using TypeShared = std::shared_ptr<T>;

    protected:
        Recycler();
        virtual ~Recycler();

    public:
        DISABLE_COPY_MOVE(Recycler)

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

    protected:
        [[nodiscard]] static bool IsInitialized() noexcept;
        void Initial(size_t capacity = kRecyclerMinimumCapacity);

        virtual Type *Create(const RecyclerHandle &) const = 0;

        Type *Acquire();
        TypeUnique AcquireUnique();
        TypeShared AcquireShared();

        void Shrink();

    private:
        void Recycle(ThreadID tid, Type *ptr);

        ConcurrentQueue<Type *> *GetWeakQueue(ThreadID tid) const;

    private:
        static thread_local stack<Type *, vector<Type *>> kStack;
        static thread_local ThreadID kThreadID;
        static thread_local int64_t kUsage;

        size_t half_collect_;
        size_t full_collect_;
        size_t min_capacity_;
        double collect_threshold_;
        double collect_rate_;

        mutable shared_mutex mutex_;
        flat_hash_map<ThreadID, ConcurrentQueue<Type *> *> weak_queue_;
    };

    template<class T>
    Recycler<T>::Type *Recycler<T>::Acquire() {
        static_assert(std::derived_from<Type, Recyclable>, "Recycler element must be derived from Recyclable");

        if (kUsage < 0) {
            throw std::runtime_error("Recycler is not yet initial");
        }

        if (kStack.empty()) {
            if (auto *weak = GetWeakQueue(kThreadID); weak != nullptr && weak->size_approx() > 0) {
                vector<Type *> bulk(16);

                while (true) {
                    size_t num = weak->try_dequeue_bulk(bulk.data(), 16);

                    if (num == 0)
                        break;

                    while (num-- > 0)
                        kStack.push(bulk[num]);
                }
            }
        }

        if (!kStack.empty()) {
            auto *elem = kStack.top();
            kStack.pop();

            ++kUsage;

            elem->OnAcquire();
            return elem;
        }

        auto *elem = this->Create(RecyclerHandle(this));
        ++kUsage;

        elem->OnAcquire();
        return elem;
    }

    template<class T>
    Recycler<T>::TypeUnique Recycler<T>::AcquireUnique() {
        auto *ptr = this->Acquire();
        if (ptr != nullptr) {
            return { ptr, RecyclerDeleter{} };
        }
        return nullptr;
    }


    template<class T>
    Recycler<T>::TypeShared Recycler<T>::AcquireShared() {
        auto *ptr = this->Acquire();
        if (ptr != nullptr) {
            return { ptr, RecyclerDeleter{} };
        }
        return nullptr;
    }

    template<class T>
    void Recycler<T>::SetHalfCollect(const int num) {
        half_collect_ = num;
    }

    template<class T>
    void Recycler<T>::SetFullCollect(const int num) {
        full_collect_ = num;
    }

    template<class T>
    void Recycler<T>::SetMinimumCapacity(const int num) {
        min_capacity_ = num;
    }

    template<class T>
    void Recycler<T>::SetCollectThreshold(const double threshold) {
        collect_threshold_ = threshold;
    }

    template<class T>
    void Recycler<T>::SetCollectRate(const double rate) {
        collect_rate_ = rate;
    }

    template<class T>
    void Recycler<T>::Shrink() {
        const size_t idle  = kStack.size();
        const size_t total = kUsage + idle;

        if (idle < half_collect_)
            return;

        if (const double usage_rate = (static_cast<double>(kUsage) / static_cast<double>(total));
            idle < full_collect_ && usage_rate > collect_threshold_
        ) {
            return;
        }

        auto num = static_cast<size_t>(std::floor(static_cast<float>(total) * collect_rate_));

        if (total - num < min_capacity_)
            num = total - min_capacity_;

        if (num <= 0)
            return;

        while (num-- > 0 && !kStack.empty()) {
            delete kStack.top();
            kStack.pop();
        }
    }

    template<class T>
    bool Recycler<T>::IsInitialized() noexcept {
        return kThreadID != std::thread::id() && kUsage >= 0;
    }

    template<class T>
    void Recycler<T>::Initial(const size_t capacity) {
        if (kThreadID == std::thread::id()) {
            kThreadID = std::this_thread::get_id();
        }

        if (kUsage >= 0) {
            return;
        }

        for (auto idx = capacity; idx > 0; --idx) {
            auto *elem = this->Create(RecyclerHandle(this));
            kStack.push(elem);
        }

        kUsage = 0;

        unique_lock lock(mutex_);
        weak_queue_[kThreadID] = new ConcurrentQueue<Type *>();
    }

    template<class T>
    void Recycler<T>::Recycle(const ThreadID tid, Type *ptr) {
        if (!ptr)
            return;

        if (tid == kThreadID) {
            kStack.push(ptr);
            --kUsage;
            return;
        }

        if (auto *weak = GetWeakQueue(tid)) {
            weak->enqueue(ptr);
            return;
        }

        delete ptr;
    }

    template<class T>
    ConcurrentQueue<typename Recycler<T>::Type *> *Recycler<T>::GetWeakQueue(const ThreadID tid) const {
        shared_lock lock(mutex_);
        const auto it = weak_queue_.find(tid);
        return it != weak_queue_.end() ? it->second : nullptr;
    }

    template<class T>
    constexpr void Recycler<T>::RecyclerDeleter::operator()(Type *ptr) const noexcept {
        static_assert(std::derived_from<Type, Recyclable>, "Recycler element must be derived from Recyclable");
        if (ptr) {
            ptr->Recycle();
        }
    }

    template<class T>
    Recycler<T>::RecyclerHandle::RecyclerHandle(Recycler *ptr)
        : owner(ptr),
          tid(std::this_thread::get_id()) {
        static_assert(std::derived_from<Type, Recyclable>, "Recycler element must be derived from Recyclable");
    }

    template<class T>
    Recycler<T>::RecyclerHandle::RecyclerHandle(const RecyclerHandle &rhs)
        : owner(rhs.owner),
          tid(rhs.tid) {
    }

    template<class T>
    void Recycler<T>::RecyclerHandle::OnAcquire() {
        flag.clear(std::memory_order_release);
    }

    template<class T>
    void Recycler<T>::RecyclerHandle::OnRecycle(Type *ptr) {
        if (flag.test_and_set(std::memory_order_acquire))
            return;

        if (owner) {
            owner->Recycle(tid, ptr);
            return;
        }
        delete ptr;
    }

    template<class T>
    Recycler<T>::Recycler()
        : half_collect_(kRecyclerHalfCollect),
          full_collect_(kRecyclerFullCollect),
          min_capacity_(kRecyclerMinimumCapacity),
          collect_threshold_(kRecyclerCollectThreshold),
          collect_rate_(kRecyclerCollectRate) {
    }

    template<class T>
    Recycler<T>::~Recycler() {
        while (!kStack.empty()) {
            delete kStack.top();
            kStack.pop();
        }

        ConcurrentQueue<Type *> *weak = nullptr; {
            unique_lock lock(mutex_);
            const auto it = weak_queue_.find(kThreadID);
            if (it != weak_queue_.end()) {
                weak = it->second;
            }
            weak_queue_.erase(it);
        }

        if (weak != nullptr) {
            vector<Type *> bulk(16);

            while (true) {
                size_t num = weak->try_dequeue_bulk(bulk.data(), 16);

                if (num == 0)
                    break;

                while (num-- > 0) {
                    delete bulk[num];
                }
            }

            delete weak;
        }
    }

    template<class T>
    thread_local stack<kClearType<T> *, vector<kClearType<T> *> > Recycler<T>::kStack;

    template<class T>
    thread_local ThreadID Recycler<T>::kThreadID;

    template<class T>
    thread_local int64_t Recycler<T>::kUsage = -1;
}


// #define DECLARE_RECYCLER(type)                                  \
// class _##type##Pool final : public Recycler<type> {             \
//     friend class type;                                          \
// protected:                                                      \
//     type *Create(const RecyclerHandle &handle) const override;  \
// public:                                                         \
//     static _##type##Pool *Instance();                           \
// };
//
//
// #define IMPLEMENT_RECYCLER(type)                                    \
// type *_##type##Pool::Create(const RecyclerHandle &handle) const {   \
//     return new type(handle);                                        \
// }                                                                   \
// _##type##Pool *_##type##Pool::Instance() {                          \
//     static auto *_inst = new _##type##Pool();                       \
//     if (!IsInitialized()) {                                         \
//         _inst->Initial();                                           \
//     }                                                               \
//     return _inst;                                                   \
// }


#define DECLARE_RECYCLER_GET(type)                                  \
private:                                                            \
    template<class T>                                               \
    friend class uranus::Recycler;                                  \
    friend class _##type##Pool;                                     \
    using type##RecyclerHandle = Recycler<type>::RecyclerHandle;    \
public:                                                             \
    using type##Unique = Recycler<type>::TypeUnique;                \
    using type##Shared = Recycler<type>::TypeShared;                \
    static type *Get();                                             \
    static type##Unique GetUnique();                                \
    static type##Shared GetShared();                                \
    static void ShrinkPool();                                       \
private:


#define IMPLEMENT_RECYCLER_GET(type)                            \
class _##type##Pool final : public Recycler<type> {             \
    friend class type;                                          \
protected:                                                      \
    type *Create(const RecyclerHandle &handle) const override { \
        return new type(handle);                                \
    }                                                           \
public:                                                         \
    static _##type##Pool *Instance() {                          \
        static auto *_inst = new _##type##Pool();               \
        if (!IsInitialized()) {                                 \
            _inst->Initial();                                   \
        }                                                       \
        return _inst;                                           \
    }                                                           \
};                                                              \
type *type::Get() {                                             \
    return _##type##Pool::Instance()->Acquire();                \
}                                                               \
type::type##Unique type::GetUnique() {                          \
    return _##type##Pool::Instance()->AcquireUnique();          \
}                                                               \
type::type##Shared type::GetShared() {                          \
    return _##type##Pool::Instance()->AcquireShared();          \
}                                                               \
void type::ShrinkPool() {                                       \
    _##type##Pool::Instance()->Shrink();                        \
}
