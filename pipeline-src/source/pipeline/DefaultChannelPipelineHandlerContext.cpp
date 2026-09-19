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
}
