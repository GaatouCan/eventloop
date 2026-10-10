#pragma once

#include "recycler.export.h"

#include <common/IdentFactory.h>
#include <common/internal/ConcurrentQueue.h>

#include <thread>
#include <cassert>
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
    using ThreadID = std::thread::id;
    using absl::flat_hash_map;
    using moodycamel::ConcurrentQueue;

    class Recyclable;
    class RecyclerHandle;

    class RECYCLER_API Recycler {

        struct ElementDeleter final {
            void operator()(Recyclable *ptr) const noexcept;
        };

        using Element = unique_ptr<Recyclable, ElementDeleter>;

        struct ThreadLocalNode final {
            stack<Element, vector<Element>> stack;
            ThreadID tid;
            int64_t usage = -1;
        };

    protected:
        Recycler();
        virtual ~Recycler();

    public:
        Recyclable *Acquire();
        void Recycle(std::thread::id tid, Recyclable *ptr);

    protected:
        [[nodiscard]] bool IsInitialized() const noexcept;
        void Initial(size_t capacity);

        virtual Recyclable *Create(RecyclerHandle &&handle) = 0;

    private:
        [[nodiscard]] ThreadLocalNode *GetThreadLocalNode() const noexcept;
        [[nodiscard]] ConcurrentQueue<Element> *GetWeakQueue(ThreadID id) const noexcept;

    private:
        static thread_local flat_hash_map<int, unique_ptr<ThreadLocalNode>> kNodes;

        const int id_;

        mutable shared_mutex mutex_;
        flat_hash_map<ThreadID, ConcurrentQueue<Element> *> weak_queue_;
    };

}
