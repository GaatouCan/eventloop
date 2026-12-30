#pragma once

#include "actor/Envelope.h"

#include <exception>
#include <system_error>


namespace uranus::actor {

    using std::error_code;
    using std::exception_ptr;

    /**
     * 流水线与处理器上下文共用的入站事件入口。流水线从头开始查找，
     * 上下文从当前节点之后继续。只有掩码匹配的处理器会收到对应事件。
     **/
    class ACTOR_API ActorShellInboundInvoker {

    public:
        ActorShellInboundInvoker();
        virtual ~ActorShellInboundInvoker();

        // 向下一个订阅 kActive 的处理器传递 Shell 启动事件。
        virtual void fireShellActive() = 0;

        // 向下一个订阅 kInactive 的处理器传递 Shell 停止事件。
        virtual void fireShellInactive() = 0;

        // 把当前信封移交给下一个订阅 kReceived 的处理器，直接在本次调用中分派。
        virtual void fireEnvelope(Envelope &&evl) = 0;

        virtual void fireBeginProcess() = 0;

        virtual void fireAfterProcess() = 0;

        virtual void fireDispose(Envelope &&evl) = 0;

        // 将错误码传给下一个订阅 kErrorCode 的处理器。
        virtual void fireErrorCode(error_code ec) = 0;

        // 将异常传给下一个订阅 kException 的处理器，分派过程中不能向外抛出异常。
        virtual void fireException(exception_ptr ex) noexcept = 0;
    };
}
