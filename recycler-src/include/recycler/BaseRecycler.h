#pragma once

#include "recycler.export.h"

#include <common/ConcurrentQueue.h>
#include <common/noncopy.h>

#include <shared_mutex>
#include <stack>
#include <thread>
#include <vector>
#include <absl/container/flat_hash_map.h>


namespace uranus::recycler {

    // using std::vector;
    // using std::stack;
    // using std::shared_mutex;
    // using std::shared_lock;
    // using std::unique_lock;
    // using std::unique_ptr;
    // using std::shared_ptr;
    // using std::make_unique;
    // using ThreadID = std::thread::id;
    // using absl::flat_hash_map;
    // using moodycamel::ConcurrentQueue;
    //
    // class Recyclable;
    // class RecyclerHandle;
    // class BaseRecycler;
    //
    // namespace detail {
    //     struct ElementDeleter final {
    //         void operator()(Recyclable *ptr) const noexcept;
    //     };
    //
    //     using RecyclerElement = unique_ptr<Recyclable, ElementDeleter>;
    //
    //     struct ThreadLocalData final {
    //         BaseRecycler * const owner;
    //         stack<RecyclerElement, vector<RecyclerElement>> stack;
    //         ThreadID tid;
    //         int64_t usage;
    //
    //         ThreadLocalData() = delete;
    //
    //         explicit ThreadLocalData(BaseRecycler *recycler);
    //         ~ThreadLocalData();
    //
    //         DISABLE_COPY_MOVE(ThreadLocalData)
    //     };
    // }
    //
    // class RECYCLER_API BaseRecycler {
    //
    //     friend class detail::ThreadLocalData;
    //     using QueueType = ConcurrentQueue<detail::RecyclerElement>;
    //
    //     static constexpr int    kRecyclerHalfCollect        = 256;
    //     static constexpr int    kRecyclerFullCollect        = 512;
    //     static constexpr float  kRecyclerCollectThreshold   = 0.3f;
    //     static constexpr float  kRecyclerCollectRate        = 0.5f;
    //     static constexpr int    kRecyclerMinimumCapacity    = 64;
    //
    // protected:
    //
    //     BaseRecycler();
    //     virtual ~BaseRecycler();
    //
    // public:
    //     DISABLE_COPY_MOVE(BaseRecycler)
    //
    //     Recyclable *Acquire();
    //     void Recycle(ThreadID tid, Recyclable *ptr);
    //
    //     void Shrink();
    //
    //     void SetHalfCollect(int num);
    //     void SetFullCollect(int num);
    //     void SetMinimumCapacity(int num);
    //     void SetCollectThreshold(double threshold);
    //     void SetCollectRate(double rate);
    //
    // protected:
    //     virtual Recyclable *Create(RecyclerHandle &&handle) const = 0;
    //
    // private:
    //     [[nodiscard]] detail::ThreadLocalData *GetThreadLocalData();
    //
    //     void InsertWeakQueue(ThreadID tid);
    //     void EraseWeakQueue(ThreadID tid);
    //
    //     [[nodiscard]] QueueType *GetWeakQueue(ThreadID id) const;
    //
    //     bool TryEnqueueWeak(ThreadID tid, detail::RecyclerElement &&elem);
    //
    // private:
    //     const int id_;
    //
    //     mutable shared_mutex mutex_;
    //     flat_hash_map<ThreadID, unique_ptr<QueueType>> weak_queue_;
    //
    //     size_t half_collect_;
    //     size_t full_collect_;
    //     size_t min_capacity_;
    //     double collect_threshold_;
    //     double collect_rate_;
    // };

}
