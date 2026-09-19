#include "DefaultChannelPipelineHandlerContext.h"

namespace uranus::pipeline {
    DefaultChannelPipelineHandlerContext::DefaultChannelPipelineHandlerContext(
        AbstractPipeline<ChannelHandler> *pipeline,
        const size_t index,
        string name,
        ChannelHandler *handle
    ) : DefaultPipelineHandlerContext(pipeline, index, std::move(name), handle) {
    }

    DefaultChannelPipelineHandlerContext::~DefaultChannelPipelineHandlerContext() {
    }

    DefaultChannelPipelineHandlerContext::DefaultChannelPipelineHandlerContext(
        DefaultChannelPipelineHandlerContext &&rhs
    ) noexcept : DefaultPipelineHandlerContext(std::move(rhs)) {
    }

    DefaultChannelPipelineHandlerContext &DefaultChannelPipelineHandlerContext::operator=(
        DefaultChannelPipelineHandlerContext &&rhs
    ) noexcept {
        if (this != &rhs) {
            DefaultPipelineHandlerContext::operator=(std::move(rhs));
        }

        return *this;
    }
}
