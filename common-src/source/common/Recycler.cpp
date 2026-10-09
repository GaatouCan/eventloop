#include "common/Recycler.h"

namespace uranus::detail {
    RecyclerIdentFactory::RecyclerIdentFactory()
        : IdentFactory(1) {
    }

    RecyclerIdentFactory::~RecyclerIdentFactory() = default;

    RecyclerIdentFactory *RecyclerIdentFactory::Instance() {
        static auto *inst = new RecyclerIdentFactory();
        return inst;
    }
}
