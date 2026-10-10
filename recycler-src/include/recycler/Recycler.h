#pragma once

#include "recycler.export.h"

#include <thread>
#include <cassert>
#include <shared_mutex>
#include <stack>
#include <vector>

namespace uranus::recycler {

    using std::vector;
    using std::stack;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::unique_ptr;
    using std::shared_ptr;
    using ThreadID = std::thread::id;

    class Recyclable;

    class RECYCLER_API Recycler {

        struct ElementDeleter final {
            void operator()(Recyclable *ptr) const noexcept;
        };

        struct ThreadLocalNode final {
            using StackElement = unique_ptr<Recyclable, ElementDeleter>;

            stack<StackElement, vector<StackElement>> stack;
            ThreadID tid;
            int64_t usage = -1;
        };

    protected:
        Recycler();
        virtual ~Recycler();

    public:
        Recyclable *Acquire();
        void Recycle(std::thread::id tid, Recyclable *ptr);
    };

}
