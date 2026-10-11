#pragma once

#include "Recyclable.h"

#include <atomic>
#include <thread>

namespace uranus::recycler {

    using std::atomic_flag;
    using ThreadID = std::thread::id;

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler;

    template<class T>
    class RecyclerHandle final {

        template<class U>
        requires std::derived_from<U, Recyclable>
        friend class Recycler;

    public:
        RecyclerHandle() = delete;

        explicit RecyclerHandle(Recycler<T> *recycler);

        RecyclerHandle(const RecyclerHandle &rhs);
        RecyclerHandle(RecyclerHandle &&rhs) noexcept;

        RecyclerHandle &operator=(const RecyclerHandle &) = delete;
        RecyclerHandle &operator=(RecyclerHandle &&) noexcept = delete;

        void Initial();
        void Recycle(T *ptr);

    private:
        Recycler<T> * const owner_;
        const ThreadID tid_;
        atomic_flag flag_;
    };


}
