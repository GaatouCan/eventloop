#include "DefaultChannelHandlerContext.h"

namespace uranus::pipeline {
    DefaultChannelHandlerContext::DefaultChannelHandlerContext(
        AbstractPipeline<ChannelHandler> *pipeline,
        const size_t index,
        string name,
        ChannelHandler *handle
    ) : DefaultFixedHandlerContext(pipeline, index, std::move(name), handle) {
    }

    DefaultChannelHandlerContext::~DefaultChannelHandlerContext() {
    }

    DefaultChannelHandlerContext::DefaultChannelHandlerContext(
        DefaultChannelHandlerContext &&rhs
    ) noexcept : DefaultFixedHandlerContext(std::move(rhs)) {
    }

    DefaultChannelHandlerContext &DefaultChannelHandlerContext::operator=(
        DefaultChannelHandlerContext &&rhs
    ) noexcept {
        if (this != &rhs) {
            DefaultFixedHandlerContext::operator=(std::move(rhs));
        }

        return *this;
    }
}
