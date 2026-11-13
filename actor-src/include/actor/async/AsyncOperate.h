#pragma once

#include "actor/actor.export.h"

#include <cstdint>
#include <system_error>
#include <common/noncopy.h>

namespace uranus::actor::async {

    using std::error_code;

    enum class AsyncErrorCode {
        kIdentAllocateFailed = 1,
        kOperationCanceled,
        kShellShutdown,
        kTimeout,
    };

    class ACTOR_API AsyncActorShellErrorCategory : public std::error_category {
    public:
        [[nodiscard]] constexpr const char *name() const noexcept override {
            return "AsyncActorShellErrorCategory";
        }

        [[nodiscard]] std::string message(int val) const override;

        static const std::error_category &category() noexcept {
            static AsyncActorShellErrorCategory _inst;
            return _inst;
        }
    };

    inline error_code make_error_code(AsyncErrorCode ec) noexcept {
        return { static_cast<int>(ec), AsyncActorShellErrorCategory::category() };
    }
}

template<>
struct std::is_error_code_enum<uranus::actor::async::AsyncErrorCode> : true_type {};

namespace uranus::actor::async {

    class ACTOR_API AsyncOperate {

    public:
        AsyncOperate();
        virtual ~AsyncOperate();

        DISABLE_COPY_MOVE(AsyncOperate)

        virtual void cancel(error_code = AsyncErrorCode::kOperationCanceled) noexcept = 0;

        [[nodiscard]] virtual bool cancelled() const noexcept = 0;
        [[nodiscard]] virtual bool completed() const noexcept = 0;
    };
}