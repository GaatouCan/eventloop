#pragma once

#include "Recyclable.h"
#include "internal/ConcurrentQueue.h"

#include <cmath>
#include <shared_mutex>
#include <stack>
#include <unordered_map>
#include <vector>


namespace uranus {

    using std::vector;
    using std::stack;
    using std::unordered_map;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::atomic_flag;
    using moodycamel::ConcurrentQueue;
    using ThreadID = std::thread::id;

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    template<class T>
    class Recycler {

        using Type = kClearType<T>;

        static constexpr int    kRecyclerHalfCollect        = 256;      // 半回收阈值（空闲对象数）
        static constexpr int    kRecyclerFullCollect        = 512;      // 全回收阈值（空闲对象数）
        static constexpr float  kRecyclerCollectThreshold   = 0.3f;     // 使用率阈值：低于此比例触发回收
        static constexpr float  kRecyclerCollectRate        = 0.5f;     // 回收比例（占总量的百分比）
        static constexpr int    kRecyclerMinimumCapacity    = 64;       // 池最小容量（回收后至少保留）

        friend class Handle;

    public:
        struct RecyclerDeleter {
            constexpr void operator()(Type *ptr) const noexcept;
        };

        class RecyclerHandle {

            Recycler *owner_;   // 所属 Recycler 实例
            ThreadID tid_;      // 创建该 handle 的线程 ID
            atomic_flag flag_;

        public:
            RecyclerHandle() = delete;

            explicit RecyclerHandle(Recycler *ptr);

            RecyclerHandle(const RecyclerHandle &rhs);
            RecyclerHandle &operator=(const RecyclerHandle &rhs);

            void Reset();

            // 将 ptr 回收到创建该 handle 时所在的线程
            void Recycle(Type *ptr);
        };

        // ---- 智能指针别名 ----
        // TypeUnique: unique_ptr，析构时自动调用 recycle()
        // TypeShared: shared_ptr，析构时自动调用 recycle()
        using TypeUnique = std::unique_ptr<T, RecyclerDeleter>;
        using TypeShared = std::shared_ptr<T>;

    protected:
        Recycler();
        virtual ~Recycler();

    public:
        // 不可拷贝 / 不可移动
        Recycler(const Recycler &) = delete;
        Recycler(Recycler &&) noexcept = delete;

        Recycler &operator=(const Recycler &) = delete;
        Recycler &operator=(Recycler &&) noexcept = delete;

        template<class U>
        explicit Recycler(const Recycler<U> &) = delete;

        template<class U>
        Recycler &operator=(const Recycler<U> &) = delete;

        template<class U>
        explicit Recycler(Recycler<U> &&) noexcept = delete;

        template<class U>
        Recycler &operator=(Recycler<U> &&) noexcept = delete;

        // ---- 调整回收策略（运行时可调） ----

        void SetHalfCollect(int num);          // 半回收阈值
        void SetFullCollect(int num);          // 全回收阈值
        void SetMinimumCapacity(int num);      // 最小容量
        void SetCollectThreshold(double threshold); // 使用率阈值
        void SetCollectRate(double rate);      // 回收比例


    protected:
        // 检查回收器是否已初始化且当前线程已绑定
        [[nodiscard]] static bool IsInitialized() noexcept;

        // 初始化：预分配 capacity 个对象到 kStack，并将当前线程注册到 weak_queue_
        void Initial(size_t capacity = kRecyclerMinimumCapacity);

        // 子类实现：创建新对象。handle 用于对象构造时保存回收路由信息。
        virtual Type *Create(const RecyclerHandle &) const = 0;

        virtual void Destroy(Type *ptr) const noexcept;

        // ---- 获取对象 ----
        // 返回裸指针；优先从线程本地栈取，为空则从弱队列批量窃取，
        // 仍为空则调用 create() 新建。
        virtual Type *Acquire();

        // 返回 unique_ptr，析构时自动 recycle()
        virtual TypeUnique AcquireUnique();

        // 返回 shared_ptr，析构时自动 recycle()
        virtual TypeShared AcquireShared();

        // ---- 收缩池容量 ----
        // 根据当前使用率自动计算应释放的对象数量并 delete。
        virtual void Shrink();

    private:
        void Recycle(ThreadID tid, Type *ptr);

        ConcurrentQueue<Type *> *GetWeakQueue(ThreadID tid) const;

    private:
        // ===== 线程局部静态成员 =====
        //
        // 每个线程拥有独立的 kStack、kThreadID 和 kUsage，
        // 使得本线程 acquire/recycle 全程无锁。

        // 线程本地空闲对象栈（使用 vector 作为底层容器以控制内存）
        static thread_local stack<Type *, vector<Type *> > kStack;

        // 本线程 ID（在 initial() 时绑定）
        static thread_local ThreadID kThreadID;

        // 本线程当前正在使用的对象数（-1 表示未初始化）
        static thread_local int64_t kUsage;

        // ===== 实例成员 =====

        size_t half_collect_;       // 半回收阈值
        size_t full_collect_;       // 全回收阈值
        size_t min_capacity_;       // 最小保留容量
        double collect_threshold_;  // 使用率阈值
        double collect_rate_;       // 回收比例

        mutable shared_mutex mutex_;                           // 保护 weak_queue_
        unordered_map<ThreadID, ConcurrentQueue<Type *> *> weak_queue_; // 线程ID → 弱队列
    };

    template<class T>
    void Recycler<T>::Destroy(Type *ptr) const noexcept {
        delete ptr;
    }

    // =========================================================================
    // acquire() — 获取一个对象
    //
    // 流程：
    //   1. 若线程本地 kStack 非空 → pop 栈顶，++kUsage，返回。
    //   2. 若 kStack 为空，尝试从本线程弱队列批量窃取（每次最多 16 个）
    //      到 kStack，然后回到步骤 1。
    //   3. 仍为空 → 调用 create() 新建对象，++kUsage，返回。
    // =========================================================================
    template<class T>
    Recycler<T>::Type *Recycler<T>::Acquire() {
        static_assert(std::derived_from<Type, Recyclable>, "Recycler element must be derived from Recyclable");

        if (kUsage < 0) {
            throw std::runtime_error("Recycler is not yet initial");
        }

        if (kStack.empty()) {
            // 从弱队列批量窃取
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

        // 本地栈非空 → 复用
        if (!kStack.empty()) {
            auto *elem = kStack.top();
            kStack.pop();

            ++kUsage;

            elem->handle_.Reset();
            return elem;
        }

        // 新建
        auto *elem = Create(RecyclerHandle(this));
        ++kUsage;

        elem->handle_.Reset();
        return elem;
    }

    // -------------------------------------------------------------------------
    // acquireUnique() — 返回 unique_ptr<Type, RecyclerDeleter>
    // 智能指针析构时自动调用 ptr->recycle()。
    // -------------------------------------------------------------------------
    template<class T>
    Recycler<T>::TypeUnique Recycler<T>::AcquireUnique() {
        auto *ptr = this->Acquire();
        if (ptr != nullptr) {
            return {ptr, RecyclerDeleter()};
        }
        return nullptr;
    }

    // -------------------------------------------------------------------------
    // acquireShared() — 返回 shared_ptr<Type>，带 RecyclerDeleter
    // 最后一个 shared_ptr 析构时自动 recycle()。
    // -------------------------------------------------------------------------
    template<class T>
    Recycler<T>::TypeShared Recycler<T>::AcquireShared() {
        auto *ptr = this->Acquire();
        if (ptr != nullptr) {
            return {ptr, RecyclerDeleter()};
        }
        return nullptr;
    }

    // -------------------------------------------------------------------------
    // 以下 set* 方法允许在运行时覆盖默认回收策略常量。
    // -------------------------------------------------------------------------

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

    // =========================================================================
    // shrink() — 收缩池容量
    //
    // 决策逻辑（两级门控）：
    //   半回收：idle >= half_collect_ 时才考虑回收。
    //   全回收：idle >= full_collect_ 时无条件回收；否则检查使用率
    //           usage_rate <= collect_threshold_ 才回收。
    //
    // 回收数量 = floor(total * collect_rate_)，
    // 且至少保留 min_capacity_ 个对象。
    // =========================================================================
    template<class T>
    void Recycler<T>::Shrink() {
        const size_t idle  = kStack.size();           // 空闲对象数
        const size_t total = kUsage + idle;           // 总对象数

        // 半回收门控
        if (idle < half_collect_)
            return;

        // 全回收门控（含使用率判断）
        if (const double usage_rate = (static_cast<double>(kUsage) / static_cast<double>(total));
            idle < full_collect_ && usage_rate > collect_threshold_)
            return;

        // 计算应释放数量
        auto num = static_cast<size_t>(std::floor(static_cast<float>(total) * collect_rate_));

        // 保证至少保留 min_capacity_
        if (total - num < min_capacity_)
            num = total - min_capacity_;

        if (num <= 0)
            return;

        while (num-- > 0 && !kStack.empty()) {
            this->Destroy(kStack.top());
            kStack.pop();
        }
    }

    // -------------------------------------------------------------------------
    // IsAvailable() — 线程已绑定 ID 且已初始化（kUsage >= 0）。
    // -------------------------------------------------------------------------
    template<class T>
    bool Recycler<T>::IsInitialized() noexcept {
        return kThreadID != std::thread::id() && kUsage >= 0;
    }

    // =========================================================================
    // Initial() — 初始化回收器
    //
    // 1. 将当前线程 ID 绑定到 kThreadID（若尚未绑定）。
    // 2. 若 kUsage >= 0 说明已初始化，直接返回（幂等）。
    // 3. 预分配 capacity 个对象到 kStack。
    // 4. 将 kUsage 置为 0。
    // 5. 将当前线程注册到 weak_queue_（分配新的 ConcurrentQueue）。
    // =========================================================================
    template<class T>
    void Recycler<T>::Initial(const size_t capacity) {
        if (kThreadID == std::thread::id()) {
            kThreadID = std::this_thread::get_id();
        }

        // 已初始化，幂等返回
        if (kUsage >= 0) {
            return;
        }

        // 预分配
        for (auto idx = capacity; idx > 0; --idx) {
            auto *elem = Create(RecyclerHandle(this));
            kStack.push(elem);
        }

        kUsage = 0;

        // 注册当前线程的弱队列
        unique_lock lock(mutex_);
        weak_queue_[kThreadID] = new ConcurrentQueue<Type *>();
    }

    // =========================================================================
    // recycle() — 将对象归还池
    //
    // 同线程：push 回 kStack，--kUsage（零锁）。
    // 跨线程：enqueue 到 tid 对应弱队列（无锁 ConcurrentQueue）。
    // 兜底：若目标线程无弱队列，直接 delete。
    // =========================================================================
    template<class T>
    void Recycler<T>::Recycle(const ThreadID tid, Type *ptr) {
        if (!ptr)
            return;

        // 同线程快速路径
        if (tid == kThreadID) {
            kStack.push(ptr);
            --kUsage;
            return;
        }

        // 跨线程路径
        if (auto *weak = GetWeakQueue(tid)) {
            weak->enqueue(ptr);
            return;
        }

        // 兜底：目标线程无弱队列（可能已析构）
        delete ptr;
    }

    // -------------------------------------------------------------------------
    // getWeakQueue() — 线程安全地查询 tid 对应的弱队列指针。
    // -------------------------------------------------------------------------
    template<class T>
    ConcurrentQueue<typename Recycler<T>::Type *> *Recycler<T>::GetWeakQueue(const ThreadID tid) const {
        shared_lock lock(mutex_);
        const auto it = weak_queue_.find(tid);
        return it != weak_queue_.end() ? it->second : nullptr;
    }

    // -------------------------------------------------------------------------
    // RecyclerDeleter::operator() — 自定义删除器入口，委托给 ptr->recycle()。
    // -------------------------------------------------------------------------
    template<class T>
    constexpr void Recycler<T>::RecyclerDeleter::operator()(Type *ptr) const noexcept {
        static_assert(std::derived_from<Type, Recyclable>, "Recycler element must be derived from Recyclable");
        if (ptr) {
            ptr->Recycle();
        }
    }

    // -------------------------------------------------------------------------
    // RecyclerHandle 构造 — 记录 owner_ 与创建时的线程 ID。
    // -------------------------------------------------------------------------
    template<class T>
    Recycler<T>::RecyclerHandle::RecyclerHandle(Recycler *ptr)
        : owner_(ptr) {
        static_assert(std::derived_from<Type, Recyclable>, "Recycler element must be derived from Recyclable");
        tid_ = kThreadID;
    }

    template<class T>
    Recycler<T>::RecyclerHandle::RecyclerHandle(const RecyclerHandle &rhs)
        : owner_(rhs.owner_),
          tid_(rhs.tid_) {
    }

    template<class T>
    Recycler<T>::RecyclerHandle &Recycler<T>::RecyclerHandle::operator=(const RecyclerHandle &rhs) {
        if (this != &rhs) {
            tid_ = rhs.tid_;
            owner_ = rhs.owner_;
        }
        return *this;
    }

    template<class T>
    void Recycler<T>::RecyclerHandle::Reset() {
        flag_.clear(std::memory_order_release);
    }

    // -------------------------------------------------------------------------
    // RecyclerHandle::recycle() — 将对象回收到创建该 handle 的线程。
    // -------------------------------------------------------------------------
    template<class T>
    void Recycler<T>::RecyclerHandle::Recycle(Type *ptr) {
        if (flag_.test_and_set(std::memory_order_acquire))
            return;

        if (owner_) {
            owner_->Recycle(tid_, ptr);
            return;
        }
        delete ptr;
    }

    // -------------------------------------------------------------------------
    // 构造 — 用默认常量初始化各回收策略参数。
    // -------------------------------------------------------------------------
    template<class T>
    Recycler<T>::Recycler()
        : half_collect_(kRecyclerHalfCollect),
          full_collect_(kRecyclerFullCollect),
          min_capacity_(kRecyclerMinimumCapacity),
          collect_threshold_(kRecyclerCollectThreshold),
          collect_rate_(kRecyclerCollectRate) {
    }

    // -------------------------------------------------------------------------
    // 析构 — 清空 kStack 与当前线程的弱队列，释放所有剩余对象。
    // -------------------------------------------------------------------------
    template<class T>
    Recycler<T>::~Recycler() {
        // 释放线程本地栈
        while (!kStack.empty()) {
            delete kStack.top();
            kStack.pop();
        }

        // 取出并释放当前线程的弱队列及其中所有对象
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

    // ---- thread_local 静态成员定义 ----

    template<class T>
    thread_local stack<kClearType<T> *, vector<kClearType<T> *> > Recycler<T>::kStack;

    template<class T>
    thread_local ThreadID Recycler<T>::kThreadID;

    template<class T>
    thread_local int64_t Recycler<T>::kUsage = -1;
}


#define DECLARE_RECYCLER(type)                                  \
class _##type##Pool final : public Recycler<type> {             \
    friend class type;                                          \
protected:                                                      \
    type *Create(const RecyclerHandle &handle) const override;  \
public:                                                         \
    using type##Unique = TypeUnique;                            \
    using type##Shared = TypeShared;                            \
    static _##type##Pool *Instance();                           \
    type *Acquire() override;                                   \
    type##Unique AcquireUnique() override;                      \
    type##Shared AcquireShared() override;                      \
    void Shrink() override;                                     \
};


#define IMPLEMENT_RECYCLER(type)                                    \
type *_##type##Pool::Create(const RecyclerHandle &handle) const {   \
    return new type(handle);                                        \
}                                                                   \
_##type##Pool *_##type##Pool::Instance() {                          \
    static auto *_inst = new _##type##Pool();                       \
    if (!IsInitialized()) {                                         \
        _inst->Initial();                                           \
    }                                                               \
    return _inst;                                                   \
}                                                                   \
type *_##type##Pool::Acquire() {                                    \
    return Recycler::Acquire();                                     \
}                                                                   \
_##type##Pool::type##Unique _##type##Pool::AcquireUnique() {        \
    return Recycler::AcquireUnique();                               \
}                                                                   \
_##type##Pool::type##Shared _##type##Pool::AcquireShared() {        \
    return Recycler::AcquireShared();                               \
}                                                                   \
void _##type##Pool::Shrink() {                                      \
    Recycler::Shrink();                                             \
}


#define DECLARE_RECYCLER_GET(type)                                  \
private:                                                            \
    friend class _##type##Pool;                                     \
    friend class Recycler<type>;                                    \
    using type##RecyclerHandle = Recycler<type>::RecyclerHandle;    \
public:                                                             \
    using type##Unique = Recycler<type>::TypeUnique;                \
    using type##Shared = Recycler<type>::TypeShared;                \
    static type *Get();                                             \
    static type##Unique GetUnique();                                \
    static type##Shared GetShared();                                \
private:


#define IMPLEMENT_RECYCLER_GET(type)                    \
type *type::Get() {                                     \
    return _##type##Pool::Instance()->Acquire();        \
}                                                       \
type::type##Unique type::GetUnique() {                  \
    return _##type##Pool::Instance()->AcquireUnique();  \
}                                                       \
type::type##Shared type::GetShared() {                  \
    return _##type##Pool::Instance()->AcquireShared();  \
}
