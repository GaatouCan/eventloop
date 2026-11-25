#include "runtime/PipelineHandlerFactory.h"

namespace uranus::runtime {
    PipelineHandlerFactory::PipelineHandlerFactory() {
    }

    PipelineHandlerFactory::~PipelineHandlerFactory() {
    }

    PipelineHandlerFactory &PipelineHandlerFactory::instance() {
        static PipelineHandlerFactory inst;
        return inst;
    }
}
