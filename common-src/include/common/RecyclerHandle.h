#pragma once

#include <atomic>
#include <thread>

namespace uranus::common {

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

        void initial();
        void recycle(T *ptr);

    private:
        BaseRecycler * const owner_;
        const ThreadID tid_;
        atomic_flag flag_;
    };


}
