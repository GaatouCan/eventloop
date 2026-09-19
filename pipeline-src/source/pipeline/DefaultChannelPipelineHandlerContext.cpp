#include "DefaultChannelPipelineHandlerContext.h"

namespace uranus::pipeline {
    DefaultChannelPipelineHandlerContext::DefaultChannelPipelineHandlerContext(
        AbstractPipeline<ChannelHandler> *pipeline,
        const size_t index,
        string name,
        ChannelHandler *handle
    ) : DefaultFixedPipelineHandlerContext(pipeline, index, std::move(name), handle) {
    }

    DefaultChannelPipelineHandlerContext::~DefaultChannelPipelineHandlerContext() {
    }

    DefaultChannelPipelineHandlerContext::DefaultChannelPipelineHandlerContext(
        DefaultChannelPipelineHandlerContext &&rhs
    ) noexcept : DefaultFixedPipelineHandlerContext(std::move(rhs)) {
    }

    DefaultChannelPipelineHandlerContext &DefaultChannelPipelineHandlerContext::operator=(
        DefaultChannelPipelineHandlerContext &&rhs
    ) noexcept {
        if (this != &rhs) {
            DefaultFixedPipelineHandlerContext::operator=(std::move(rhs));
        }

        return *this;
    }
}
