#include "recycler/Recyclable.h"

namespace uranus::recycler {
    Recyclable::Recyclable() = default;
    Recyclable::~Recyclable() = default;

    // namespace detail {
    //     void RecyclableDeleter::operator()(Recyclable *ptr) const noexcept {
    //         if (ptr != nullptr) {
    //             ptr->Recycle();
    //         }
    //     }
    // }
}
