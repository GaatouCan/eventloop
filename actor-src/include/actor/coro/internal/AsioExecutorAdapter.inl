#pragma once

namespace uranus::actor::coro {
    template<class Fn>
    void AsioExecutorAdapter::execute(Fn &&fn) const {
        const auto shell = shell_.lock();
        if (!shell)
            return;

        if (!enqueue_ && shell->RunInThread()) {
            std::invoke(fn);
            return;
        }


    }
}
