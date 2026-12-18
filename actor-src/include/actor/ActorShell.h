#pragma once

#include "actor/ActorContext.h"
#include "actor/Envelope.h"

#include <eventloop/Executor.h>


namespace uranus::actor {

    using eventloop::Executor;

    class BaseActor;

    /***************************************************************************
     * 将业务 Actor 与信封执行器关联。外部调用者通过队列提交消息或任务，
     * 同一 Shell 串行处理队列，不同 Shell 可以共享工作线程。
     **************************************************************************/
    class ACTOR_API ActorShell : public ActorContext, public virtual Executor<Envelope> {

    public:
        ActorShell();
        ~ActorShell() override;

        // 将信封移入此 Shell 的执行队列。调用返回不代表消息已处理，停机期间可能丢弃提交。
        virtual void pushEnvelope(Envelope &&) = 0;

        // 把可调用对象封装成 kRunnable 信封排队，由 ActorCommonInboundHandler 在此 Shell 内执行。
        virtual void runInThread(Runnable &&) = 0;

        // 借用当前绑定的业务对象。实例绑定前可能为空，跨线程操作应改为提交任务。
        [[nodiscard]] virtual BaseActor *getActor() const = 0;
    };
}
