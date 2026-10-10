#pragma once

#include "BaseRecycler.h"
#include "Recyclable.h"

namespace uranus::recycler {

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler : public BaseRecycler {

    public:
        RecyclableUnique<T> AcquireUnique();
        RecyclableShared<T> AcquireShared();
    };

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableUnique<T> Recycler<T>::AcquireUnique() {
        auto *raw = this->Acquire();
        auto *ptr = static_cast<T *>(raw);
        return { ptr, detail::RecyclableDeleter{} };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    RecyclableShared<T> Recycler<T>::AcquireShared() {
        auto *raw = this->Acquire();
        auto *ptr = static_cast<T *>(raw);
        return { ptr, detail::RecyclableDeleter{} };
    }
}
