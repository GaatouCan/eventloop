#pragma once

#include "ChannelHandlerContext.h"
#include "DefaultFixedPipeline.h"

namespace uranus::pipeline {

    class PIPELINE_API DefaultChannelHandlerContext : public ChannelHandlerContext, public DefaultFixedHandlerContext<ChannelHandler> {

    public:
        DefaultChannelHandlerContext(AbstractPipeline<ChannelHandler> *pipeline, size_t index, string name, ChannelHandler *handle);
        ~DefaultChannelHandlerContext() override;

        DefaultChannelHandlerContext(DefaultChannelHandlerContext &&rhs) noexcept;
        DefaultChannelHandlerContext &operator=(DefaultChannelHandlerContext &&rhs) noexcept;
    };
}
