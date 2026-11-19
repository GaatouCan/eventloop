#pragma once

#include "common/common.export.h"

#include <new>
#include <type_traits>

#ifdef __linux__
#include <cstddef>
#endif


namespace uranus::common {

    class COMMON_API BufferHeap final {

    public:
        static void *allocate(std::size_t size);
        static void deallocate(void *ptr);
    };

    template<typename T>
    class BufferAllocator {
    public:
        using value_type = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;
        using is_always_equal = std::true_type;

        BufferAllocator() = default;

        template<class U>
        explicit BufferAllocator(const BufferAllocator<U> &) noexcept {}

        value_type *allocate(size_t n) {
            auto *ptr = static_cast<value_type *>(BufferHeap::allocate(n * sizeof(value_type)));
            if (ptr != nullptr)
                return ptr;
            throw std::bad_alloc();
        }

        void deallocate(T *p, std::size_t) noexcept {
            BufferHeap::deallocate(p);
        }

        template<class U>
        friend bool operator==(const BufferAllocator &, const BufferAllocator<U> &) {
            return true;
        }

        template<class U>
        friend bool operator!=(const BufferAllocator &, const BufferAllocator<U> &) {
            return false;
        }
    };
}
