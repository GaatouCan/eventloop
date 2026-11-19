#pragma once

#include "pipeline/PipelineHandler.h"

#include <string>

namespace uranus::pipeline {

    using std::string;

    template<PipelineHandlerType T>
    class Pipeline {

    public:
        Pipeline() = default;
        virtual ~Pipeline() = default;

        Pipeline(const Pipeline &) = delete;
        Pipeline &operator=(const Pipeline &) = delete;

        Pipeline(Pipeline &&) noexcept = delete;
        Pipeline &operator=(Pipeline &&) noexcept = delete;

        virtual Pipeline &pushFront(T *) = 0;
        virtual Pipeline &pushBack(T *) = 0;

        virtual Pipeline &pushFront(const string &name, T *) = 0;
        virtual Pipeline &pushBack(const string &name, T *) = 0;

        virtual Pipeline &removeFirst(T *) = 0;
        virtual Pipeline &removeLast(T *) = 0;

        virtual Pipeline &insertBefore(const string &target, T *) = 0;
        virtual Pipeline &insertAfter(const string &target, T *) = 0;

        virtual Pipeline &insertBefore(const string &target, const string &name, T *) = 0;
        virtual Pipeline &insertAfter(const string &target, const string &name, T *) = 0;

        virtual Pipeline &remove(const string &name) = 0;
    };

}
