#include "recycler/RecyclerHandle.h"
#include "recycler/Recyclable.h"
#include "recycler/BaseRecycler.h"

namespace uranus::recycler {
    // RecyclerHandle::RecyclerHandle(BaseRecycler *recycler)
    //     : owner_(recycler),
    //       tid_(std::this_thread::get_id()) {
    // }
    //
    // RecyclerHandle::RecyclerHandle(const RecyclerHandle &rhs)
    //     : owner_(rhs.owner_),
    //       tid_(rhs.tid_) {
    // }
    //
    // RecyclerHandle::RecyclerHandle(RecyclerHandle &&rhs) noexcept
    //     : owner_(rhs.owner_),
    //       tid_(rhs.tid_) {
    // }
    //
    // void RecyclerHandle::Initial() {
    //     flag_.clear(std::memory_order_release);
    // }
    //
    // void RecyclerHandle::Recycle(Recyclable *ptr) {
    //     if (flag_.test_and_set(std::memory_order_acq_rel))
    //         return;
    //
    //     if (owner_ != nullptr) {
    //         owner_->Recycle(tid_, ptr);
    //         return;
    //     }
    //
    //     delete ptr;
    // }
}
