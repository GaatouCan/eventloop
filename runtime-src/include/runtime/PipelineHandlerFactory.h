#pragma once

#include "runtime/runtime.export.h"

#include <shared_mutex>
#include <absl/container/flat_hash_map.h>
#include <common/noncopy.h>


namespace uranus::runtime {

    using absl::flat_hash_map;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::lock_guard;

    class RUNTIME_API PipelineHandlerFactory final {

        PipelineHandlerFactory();
        ~PipelineHandlerFactory();

    public:
        DISABLE_COPY_MOVE(PipelineHandlerFactory)

        static PipelineHandlerFactory &instance();

    private:
        mutable shared_mutex mutex_;
    };
}
