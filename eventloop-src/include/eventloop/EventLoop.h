#pragma once

#include "eventloop/eventloop.export.h"

#include <memory>
#include <vector>
#include <functional>


namespace uranus::eventloop {

    using std::shared_ptr;
    using std::vector;
    using std::function;


    class EVENTLOOP_API EventLoop {

    public:
        EventLoop();
        virtual ~EventLoop();

        EventLoop(const EventLoop&) = delete;
        EventLoop &operator=(const EventLoop&) = delete;

        EventLoop(EventLoop &&) noexcept = delete;
        EventLoop &operator=(EventLoop &&) noexcept = delete;

        virtual void Run(int num) = 0;
        virtual void Shutdown() = 0;

    protected:
        virtual void CleanUp() = 0;
    };
}
