#pragma once

namespace uranus::recycler {
    template<class T>
    RecyclerHandle<T>::RecyclerHandle(BaseRecycler *recycler)
        : owner_(recycler),
          tid_(std::this_thread::get_id()) {
        static_assert(std::derived_from<T, Recyclable>);
    }

    template<class T>
    RecyclerHandle<T>::RecyclerHandle(const RecyclerHandle &rhs)
        : owner_(rhs.owner_),
          tid_(rhs.tid_) {
    }

    template<class T>
    RecyclerHandle<T>::RecyclerHandle(RecyclerHandle &&rhs) noexcept
        : owner_(rhs.owner_),
          tid_(rhs.tid_) {
    }

    template<class T>
    void RecyclerHandle<T>::Initial() {
        flag_.clear(std::memory_order_release);
    }

    template<class T>
    void RecyclerHandle<T>::Recycle(T *ptr) {
        if (flag_.test_and_set(std::memory_order_acq_rel))
            return;

        if (owner_ != nullptr) {
            static_cast<Recycler<T> *>(owner_)->Recycle(tid_, ptr);
            return;
        }

        delete ptr;
    }
}
