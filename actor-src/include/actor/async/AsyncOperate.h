#pragma once

#include "actor/actor.export.h"
#include "actor/async/AsyncErrorCode.h"

#include <system_error>
#include <common/noncopy.h>


namespace uranus::actor::async {

    using std::error_code;

    class ACTOR_API AsyncOperate {

    public:
        AsyncOperate();
        virtual ~AsyncOperate();

        DISABLE_COPY_MOVE(AsyncOperate)

        virtual void cancel(error_code = AsyncErrorCode::kOperationCanceled) noexcept = 0;
        virtual void detach() = 0;

        [[nodiscard]] virtual bool cancelled() const noexcept = 0;
        [[nodiscard]] virtual bool completed() const noexcept = 0;
    };
}