#pragma once

#include <functional>

namespace uranus::actor::async {
    // template<class Fn>
    // void AsioExecutorAdapter::execute(Fn &&fn) const {
    //     auto *shell = shell_;
    //     if (!shell)
    //         return;
    //
    //     if (!enqueue_ && shell->RunInThread()) {
    //         std::invoke(fn);
    //         return;
    //     }
    //     // TODO: 扩展 Envelope 后，将 fn 转存并投递到所属 Shell 的队列。
    // }
}
