#pragma once

#include "actor/actor.export.h"
#include "actor/async/AsyncErrorCode.h"

#include <system_error>
#include <common/noncopy.h>


namespace uranus::actor::async {

    using std::error_code;

    /***************************************************************************
     * 由 AsyncActorShell 按操作 ID 持有的异步状态。仅在所属 Shell 内读写操作和注册表。
     * 完成回调可能立即重入，调用前先标记完成并解除与发起对象的关联。
     * Shell 清理时会直接分离并销毁操作，因此资源清理应依靠 RAII。
     **************************************************************************/
    class ACTOR_API AsyncOperate {

    public:
        AsyncOperate();
        virtual ~AsyncOperate();

        DISABLE_COPY_MOVE(AsyncOperate)

        // 未完成时用 ec 通知调用方取消。回调可能同步执行，重复取消不能再次通知。
        virtual void cancel(error_code = AsyncErrorCode::kOperationCanceled) = 0;

        // 解除与发起对象的双向关联，不调用完成回调。发起对象销毁后不得再访问它。
        virtual void detach() = 0;

        // 报告该操作是否已被取消。取消后仍可能收到对应的超时或响应信封。
        [[nodiscard]] virtual bool cancelled() const noexcept = 0;

        // 报告是否已触发完成回调，供分派逻辑避免重复完成。
        [[nodiscard]] virtual bool completed() const noexcept = 0;
    };
}
