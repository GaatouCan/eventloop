#pragma once

#include "recycler.export.h"

#include <atomic>
#include <thread>

namespace uranus::recycler {

    using std::atomic_flag;
    using ThreadID = std::thread::id;

    class BaseRecycler;

    template<class T>
    class RecyclerHandle final {

    public:
        RecyclerHandle() = delete;

        explicit RecyclerHandle(BaseRecycler *recycler);

        RecyclerHandle(const RecyclerHandle &rhs);
        RecyclerHandle(RecyclerHandle &&rhs) noexcept;

        RecyclerHandle &operator=(const RecyclerHandle &) = delete;
        RecyclerHandle &operator=(RecyclerHandle &&) noexcept = delete;

        void Initial();
        void Recycle(T *ptr);

    private:
        BaseRecycler * const owner_;
        const ThreadID tid_;
        atomic_flag flag_;
    };


}
