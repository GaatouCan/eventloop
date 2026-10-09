#pragma once

#include "IdentFactory.h"
#include "Recyclable.h"
#include "internal/ConcurrentQueue.h"

#include <cassert>
#include <shared_mutex>
#include <stack>
#include <vector>

#include <absl/container/flat_hash_map.h>

#ifdef RECYCLER_SPDLOG_ACTIVE
#include <spdlog/spdlog.h>
#include <spdlog/fmt/std.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#endif


namespace uranus {

    using std::vector;
    using std::stack;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using moodycamel::ConcurrentQueue;
    using absl::flat_hash_map;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    namespace detail {
        class COMMON_API RecyclerIdentFactory final : public IdentFactory<int> {
            RecyclerIdentFactory();
            ~RecyclerIdentFactory() override;
        public:
            static RecyclerIdentFactory *Instance();
        };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler : public BaseRecycler {

        static constexpr int    kRecyclerHalfCollect        = 256;
        static constexpr int    kRecyclerFullCollect        = 512;
        static constexpr float  kRecyclerCollectThreshold   = 0.3f;
        static constexpr float  kRecyclerCollectRate        = 0.5f;
        static constexpr int    kRecyclerMinimumCapacity    = 64;

    public:
        using Type = kClearType<T>;
        using TypeUnique = unique_ptr<Type, RecyclerDeleter>;
        using TypeShared = shared_ptr<Type>;

    protected:
        Recycler();
        ~Recycler() override;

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

        virtual Type *Create(RecyclerHandle &&) const = 0;

        Recyclable *Acquire() override;
        TypeUnique AcquireUnique();
        TypeShared AcquireShared();

        void Recycle(ThreadID tid, Recyclable *ptr) override;

        void Shrink();

    private:
        ConcurrentQueue<Type *> *GetWeakQueue(ThreadID tid) const;

    protected:
        int id_;

#ifdef RECYCLER_SPDLOG_ACTIVE
        shared_ptr<spdlog::logger> logger_;
#endif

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
    requires std::derived_from<T, Recyclable>
    Recyclable *Recycler<T>::Acquire() {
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

                    while (num-- > 0) {
                        kStack.push(bulk[num]);
                    }

#ifdef RECYCLER_SPDLOG_ACTIVE
                    SPDLOG_LOGGER_TRACE(logger_, "Recycler[{} - {}] steal from weak, num: {}", id_, kThreadID, num);
#endif
                }
            }
        }

        if (!kStack.empty()) {
            auto *elem = kStack.top();
            kStack.pop();

            ++kUsage;
            elem->Initial();

#ifdef RECYCLER_SPDLOG_ACTIVE
            SPDLOG_LOGGER_TRACE(logger_, "Recycler[{} - {}] acquire element", id_, kThreadID);
#endif
            return elem;
        }

        auto *elem = this->Create(RecyclerHandle(this));
        ++kUsage;
        elem->Initial();

#ifdef RECYCLER_SPDLOG_ACTIVE
        SPDLOG_LOGGER_TRACE(logger_, "Recycler[{} - {}] acquire element with construct", id_, kThreadID);
#endif
        return elem;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::TypeUnique Recycler<T>::AcquireUnique() {
        auto *raw = this->Acquire();
        assert(dynamic_cast<Type *>(raw) != nullptr);
        assert(static_cast<Type *>(raw) == dynamic_cast<Type *>(raw));
        return { static_cast<Type *>(raw), RecyclerDeleter{} };
    }


    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::TypeShared Recycler<T>::AcquireShared() {
        auto *raw = this->Acquire();
        assert(dynamic_cast<Type *>(raw) != nullptr);
        assert(static_cast<Type *>(raw) == dynamic_cast<Type *>(raw));
        return { static_cast<Type *>(raw), RecyclerDeleter{} };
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

#ifdef RECYCLER_SPDLOG_ACTIVE
        SPDLOG_LOGGER_DEBUG(logger_, "Recycler[{}-{}] shrink, num: {}", id_, kThreadID, num);
#endif

        while (num-- > 0 && !kStack.empty()) {
            delete kStack.top();
            kStack.pop();
        }
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    bool Recycler<T>::IsInitialized() noexcept {
        return kThreadID != std::thread::id() && kUsage >= 0;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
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

#ifdef RECYCLER_SPDLOG_ACTIVE
        SPDLOG_LOGGER_DEBUG(logger_, "Recycler[{}-{}] initial with capacity: {}", kThreadID, id, capacity);
#endif

        kUsage = 0;

        unique_lock lock(mutex_);
        weak_queue_[kThreadID] = new ConcurrentQueue<Type *>();
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    void Recycler<T>::Recycle(const ThreadID tid, Recyclable *ptr) {
        if (ptr == nullptr)
            return;

        assert(dynamic_cast<Type *>(ptr) != nullptr);
        assert(static_cast<Type *>(ptr) == dynamic_cast<Type *>(ptr));

        auto *elem = static_cast<Type *>(ptr);

        if (tid == kThreadID) {
            kStack.push(elem);
            --kUsage;
#ifdef RECYCLER_SPDLOG_ACTIVE
            SPDLOG_LOGGER_TRACE(logger_, "Recycler[{}-{}] direct recycle", id_, kThreadID);
#endif
            return;
        }

        if (auto *weak = GetWeakQueue(tid)) {
            weak->enqueue(elem);
#ifdef RECYCLER_SPDLOG_ACTIVE
            SPDLOG_LOGGER_TRACE(logger_, "Recycler[{}-{}] enqueue to weak", id_, kThreadID);
#endif
            return;
        }

#ifdef RECYCLER_SPDLOG_ACTIVE
        SPDLOG_LOGGER_WARN(logger_, "Recycler[{}-{}] delete element in recycle", id_, kThreadID);
#endif
        delete elem;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    ConcurrentQueue<typename Recycler<T>::Type *> *Recycler<T>::GetWeakQueue(const ThreadID tid) const {
        shared_lock lock(mutex_);
        const auto it = weak_queue_.find(tid);
        return it != weak_queue_.end() ? it->second : nullptr;
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::Recycler()
        : id_(detail::RecyclerIdentFactory::Instance()->AcquireID()),
          half_collect_(kRecyclerHalfCollect),
          full_collect_(kRecyclerFullCollect),
          min_capacity_(kRecyclerMinimumCapacity),
          collect_threshold_(kRecyclerCollectThreshold),
          collect_rate_(kRecyclerCollectRate) {
#ifdef RECYCLER_SPDLOG_ACTIVE
        logger_ = spdlog::stdout_color_mt(fmt::format("Recycler_{}", id_));
        logger_->set_level(spdlog::level::trace);

        SPDLOG_LOGGER_INFO(logger_, "Recycler[{}](type: {}) created", id_, typeid(Type).name());
#endif
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    Recycler<T>::~Recycler() {
        while (!kStack.empty()) {
            delete kStack.top();
            kStack.pop();
        }

        ConcurrentQueue<Type *> *weak = nullptr;

        {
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
#ifdef RECYCLER_SPDLOG_ACTIVE
        SPDLOG_LOGGER_INFO(logger_, "Recycler[{}](type: {}) destroyed", id_, typeid(Type).name());
#endif
        detail::RecyclerIdentFactory::Instance()->RecycleID(id_);
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    thread_local stack<kClearType<T> *, vector<kClearType<T> *> > Recycler<T>::kStack;

    template<class T>
    requires std::derived_from<T, Recyclable>
    thread_local ThreadID Recycler<T>::kThreadID;

    template<class T>
    requires std::derived_from<T, Recyclable>
    thread_local int64_t Recycler<T>::kUsage = -1;
}

