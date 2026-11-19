#include "common/BufferHeap.h"
#include "common/noncopy.h"

#include <mimalloc.h>


namespace uranus::common {
    namespace {
        struct ThreadHeap {
            mi_heap_t *heap = mi_heap_new();

            ThreadHeap() noexcept = default;

            DISABLE_COPY_MOVE(ThreadHeap)

            ~ThreadHeap() noexcept {
                if (heap) {
                    mi_heap_delete(heap);
                }
            }
        };
    }

    void *BufferHeap::allocate(const std::size_t size) {
        thread_local ThreadHeap heap;
        return mi_heap_malloc(heap.heap, size);
    }

    void BufferHeap::deallocate(void *ptr) {
        if (ptr) {
            mi_free(ptr);
        }
    }
}
