#pragma once

#include "common.export.h"
#include "noncopy.h"

#include <atomic>
#include <thread>

namespace uranus {

    using std::thread;
    using std::atomic_flag;
    using ThreadID = thread::id;

    class Recyclable;

    class COMMON_API BaseRecycler {

        friend class RecyclerHandle;

    protected:
        BaseRecycler();
        virtual ~BaseRecycler();

    public:
        DISABLE_COPY_MOVE(BaseRecycler)

    protected:
        virtual Recyclable *Acquire() = 0;
        virtual void Recycle(ThreadID tid, Recyclable *ptr) = 0;
    };

    class COMMON_API RecyclerHandle final {

    public:
        RecyclerHandle() = delete;

        explicit RecyclerHandle(BaseRecycler *recycler);
        ~RecyclerHandle();

        RecyclerHandle(const RecyclerHandle &rhs);
        RecyclerHandle(RecyclerHandle &&rhs) noexcept;

        RecyclerHandle &operator=(const RecyclerHandle &rhs) = delete;
        RecyclerHandle &operator=(RecyclerHandle &&rhs) noexcept = delete;

        void Initial();
        void Recycle(Recyclable *ptr);

    private:
        BaseRecycler * const recycler_;
        const ThreadID tid_;
        atomic_flag flag_;
    };

    struct COMMON_API RecyclerDeleter final {
        void operator()(Recyclable *ptr) const noexcept;
    };
}
