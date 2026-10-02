#pragma once

#include "eventloop.export.h"

#include <common/Singleton.h>
#include <absl/container/flat_hash_set.h>


namespace uranus::eventloop {

    class BaseEventLoop;

    using absl::flat_hash_set;

    class EVENTLOOP_API EventLoopMonitor : public Singleton<EventLoopMonitor> {

        friend class Singleton;

        EventLoopMonitor();
        ~EventLoopMonitor() override;

    public:
        void Register(BaseEventLoop *loop);

    private:
        flat_hash_set<BaseEventLoop *> loops_;
    };

}
