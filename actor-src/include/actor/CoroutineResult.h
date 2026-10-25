#pragma once

#include "actor.export.h"
#include "Package.h"

#include <cstdint>
#include <system_error>

namespace uranus::actor {

    using PackageUnique = Package::PackageUnique;

    /** 协程等待结果的错误码 */
    enum class CoroutineErrc : int {
        kSuccess    = 0,
        /** timer 被 CancelTimer 取消 */
        kCancelled  = 1,
        /** rpc 请求超时 */
        kTimeout    = 2,
        /** shell 已终止（Dispose 中或之后发起的等待） */
        kTerminated = 3,
    };

    ACTOR_API const std::error_category &CoroutineCategory();
    ACTOR_API std::error_code make_error_code(CoroutineErrc errc);

    /** timer 等待结果；取消或意外终止时 tick 为 -1 */
    struct TimerResult {
        int64_t tick = -1;
        std::error_code ec;
    };

    /** rpc 等待结果；超时或意外终止时 package 为空 */
    struct RequestResult {
        PackageUnique package;
        std::error_code ec;
    };
}

template<>
struct std::is_error_code_enum<uranus::actor::CoroutineErrc> : std::true_type {
};
