#pragma once

#include "recycler.export.h"

#include <atomic>
#include <thread>

namespace uranus::recycler {

    using std::atomic_flag;
    using ThreadID = std::thread::id;

    class Recycler;
    class Recyclable;

    class RECYCLER_API RecyclerHandle final {

    public:
        RecyclerHandle() = delete;

        explicit RecyclerHandle(Recycler *recycler);

        RecyclerHandle(const RecyclerHandle &rhs);
        RecyclerHandle(RecyclerHandle &&rhs) noexcept;

        RecyclerHandle &operator=(const RecyclerHandle &) = delete;
        RecyclerHandle &operator=(RecyclerHandle &&) noexcept = delete;

        void Initial();
        void Recycle(Recyclable *ptr);

    private:
        Recycler * const owner_;
        const ThreadID tid_;
        atomic_flag flag_;
    };
}
