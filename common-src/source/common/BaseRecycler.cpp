#include "common/BaseRecycler.h"
#include "common/Recyclable.h"

namespace uranus {
    BaseRecycler::BaseRecycler() = default;
    BaseRecycler::~BaseRecycler() = default;

    RecyclerHandle::RecyclerHandle(BaseRecycler *recycler)
        : recycler_(recycler),
          tid_(std::this_thread::get_id()) {
    }

    RecyclerHandle::~RecyclerHandle() = default;

    RecyclerHandle::RecyclerHandle(const RecyclerHandle &rhs)
        : recycler_(rhs.recycler_),
          tid_(rhs.tid_) {
    }

    RecyclerHandle::RecyclerHandle(RecyclerHandle &&rhs) noexcept
        : recycler_(rhs.recycler_),
          tid_(rhs.tid_) {
    }

    void RecyclerHandle::Initial() {
        flag_.clear(std::memory_order_release);
    }

    void RecyclerHandle::Recycle(Recyclable *ptr) {
        if (flag_.test_and_set(std::memory_order_acq_rel))
            return;

        if (recycler_) {
            recycler_->Recycle(tid_, ptr);
            return;
        }

        delete ptr;
    }

    void RecyclerDeleter::operator()(Recyclable *ptr) const noexcept {
        ptr->Recycle();
    }
}
