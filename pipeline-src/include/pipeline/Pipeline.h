#pragma once

#include "PipelineHandler.h"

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

        virtual Pipeline &PushFront(T *) = 0;
        virtual Pipeline &PushBack(T *) = 0;

        virtual Pipeline &PushFront(const string &name, T *) = 0;
        virtual Pipeline &PushBack(const string &name, T *) = 0;

        virtual Pipeline &RemoveFirst(T *) = 0;
        virtual Pipeline &RemoveLast(T *) = 0;

        virtual Pipeline &InsertBefore(const string &targetName, T *) = 0;
        virtual Pipeline &InsertAfter(const string &targetName, T *) = 0;

        virtual Pipeline &InsertBefore(const string &targetName, const string &name, T *) = 0;
        virtual Pipeline &InsertAfter(const string &targetName, const string &name, T *) = 0;

        virtual Pipeline &Remove(const string &name) = 0;
    };

}
