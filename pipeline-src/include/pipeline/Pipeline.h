#pragma once

#include "PipelineHandler.h"

#include <common/noncopy.h>
#include <string>


namespace uranus::pipeline {

    using std::string;

    template<PipelineHandlerType T>
    class Pipeline {

    public:
        Pipeline() = default;
        virtual ~Pipeline() = default;

        DISABLE_COPY_MOVE(Pipeline)

        virtual Pipeline &AddFirst(T *) = 0;
        virtual Pipeline &AddLast(T *) = 0;

        virtual Pipeline &AddFirst(const string &name, T *) = 0;
        virtual Pipeline &AddLast(const string &name, T *) = 0;

        virtual Pipeline &RemoveFirst(T *) = 0;
        virtual Pipeline &RemoveLast(T *) = 0;

        virtual Pipeline &AddBefore(const string &targetName, T *) = 0;
        virtual Pipeline &AddAfter(const string &targetName, T *) = 0;

        virtual Pipeline &AddBefore(const string &targetName, const string &name, T *) = 0;
        virtual Pipeline &AddAfter(const string &targetName, const string &name, T *) = 0;

        virtual Pipeline &Remove(const string &name) = 0;
    };

}
