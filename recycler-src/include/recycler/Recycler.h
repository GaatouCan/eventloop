#pragma once

#include "recycler.export.h"

#include <common/internal/ConcurrentQueue.h>

#include <thread>
#include <shared_mutex>
#include <stack>
#include <vector>
#include <absl/container/flat_hash_map.h>

namespace uranus::recycler {

    using std::vector;
    using std::stack;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using std::make_unique;
    using ThreadID = std::thread::id;
    using absl::flat_hash_map;
    using moodycamel::ConcurrentQueue;

    class Recyclable;
    class RecyclerHandle;

    class RECYCLER_API Recycler {

        static constexpr int    kRecyclerHalfCollect        = 256;
        static constexpr int    kRecyclerFullCollect        = 512;
        static constexpr float  kRecyclerCollectThreshold   = 0.3f;
        static constexpr float  kRecyclerCollectRate        = 0.5f;
        static constexpr int    kRecyclerMinimumCapacity    = 64;

        struct ElementDeleter final {
            void operator()(Recyclable *ptr) const noexcept;
        };

        using Element = unique_ptr<Recyclable, ElementDeleter>;

        struct ThreadLocalData final {
            Recycler * const owner;
            stack<Element, vector<Element>> stack;
            ThreadID tid;
            int64_t usage;

            ThreadLocalData() = delete;

            explicit ThreadLocalData(Recycler *recycler);
            ~ThreadLocalData();
        };

    protected:
        Recycler();
        virtual ~Recycler();

    public:
        Recyclable *Acquire();
        void Recycle(ThreadID tid, Recyclable *ptr);

        void Shrink();

        void SetHalfCollect(int num);
        void SetFullCollect(int num);
        void SetMinimumCapacity(int num);
        void SetCollectThreshold(double threshold);
        void SetCollectRate(double rate);

    protected:
        virtual Recyclable *Create(RecyclerHandle &&handle) = 0;

    private:
        [[nodiscard]] ThreadLocalData *GetThreadLocalData();

        void InsertWeakQueue(ThreadID tid);
        void EraseWeakQueue(ThreadID tid);

        [[nodiscard]] ConcurrentQueue<Element> *GetWeakQueue(ThreadID id) const;

        bool TryEnqueueWeak(ThreadID tid, Element &&elem);

    private:
        const int id_;

        mutable shared_mutex mutex_;
        flat_hash_map<ThreadID, unique_ptr<ConcurrentQueue<Element>>> weak_queue_;

        size_t half_collect_;
        size_t full_collect_;
        size_t min_capacity_;
        double collect_threshold_;
        double collect_rate_;
    };

}
