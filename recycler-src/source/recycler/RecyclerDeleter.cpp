#include "recycler/RecyclerDeleter.h"
#include "recycler/Recyclable.h"

namespace uranus::recycler {
    void RecyclerDeleter::operator()(Recyclable *ptr) const noexcept {
        if (ptr != nullptr) {
            ptr->Recycle();
        }
    }
}
