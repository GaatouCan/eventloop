#pragma once

#include "recycler.export.h"

namespace uranus::recycler {

    class Recyclable;

    struct RECYCLER_API RecyclerDeleter final {
        void operator()(Recyclable *ptr) const noexcept;
    };
}
