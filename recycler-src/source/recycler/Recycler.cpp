#include "recycler/Recycler.h"
#include "recycler/Recyclable.h"

namespace uranus::recycler {
    void Recycler::ElementDeleter::operator()(Recyclable *ptr) const noexcept {
        delete ptr;
    }

    Recycler::Recycler() {
    }

    Recycler::~Recycler() {
    }

    Recyclable *Recycler::Acquire() {
        // TODO
    }

    void Recycler::Recycle(std::thread::id tid, Recyclable *ptr) {
        // TODO
    }
}
