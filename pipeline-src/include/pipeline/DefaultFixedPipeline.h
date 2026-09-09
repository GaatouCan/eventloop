#pragma once

#include "Pipeline.h"

#include <vector>

namespace uranus::pipeline {

    using std::vector;

    template<class Ctx>
    class DefaultFixedPipeline : public virtual Pipeline<typename Ctx::HandlerType> {


    private:
        vector<Ctx> handlers_;
    };
}
