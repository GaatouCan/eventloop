#include "DefaultChannelPipelineContext.h"

namespace uranus::pipeline {
    DefaultChannelPipelineContext::DefaultChannelPipelineContext(
        AbstractPipeline<ChannelHandler> *pipeline,
        const size_t index,
        string name,
        ChannelHandler *handle
    ) : DefaultPipelineContext(pipeline, index, std::move(name), handle) {

    }

    DefaultChannelPipelineContext::~DefaultChannelPipelineContext() {
    }
}
