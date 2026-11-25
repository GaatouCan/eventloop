#pragma once

#include "pipeline/PipelineHandler.h"

#include <string>
#include <absl/functional/any_invocable.h>


namespace uranus::pipeline {

    using std::string;

    template<PipelineHandlerType T>
    class Pipeline {

    public:
        using HandlerDeleter = absl::AnyInvocable<void(T *)>;

        Pipeline() = default;
        virtual ~Pipeline() = default;

        Pipeline(const Pipeline &) = delete;
        Pipeline &operator=(const Pipeline &) = delete;

        Pipeline(Pipeline &&) noexcept = delete;
        Pipeline &operator=(Pipeline &&) noexcept = delete;

        virtual Pipeline &pushFront(T *, HandlerDeleter del = nullptr) = 0;
        virtual Pipeline &pushBack(T *, HandlerDeleter del = nullptr) = 0;

        virtual Pipeline &pushFront(const string &name, T *, HandlerDeleter del = nullptr) = 0;
        virtual Pipeline &pushBack(const string &name, T *, HandlerDeleter del = nullptr) = 0;

        virtual Pipeline &removeFirst(T *) = 0;
        virtual Pipeline &removeLast(T *) = 0;

        virtual Pipeline &insertBefore(const string &target, T *, HandlerDeleter del = nullptr) = 0;
        virtual Pipeline &insertAfter(const string &target, T *, HandlerDeleter del = nullptr) = 0;

        virtual Pipeline &insertBefore(const string &target, const string &name, T *, HandlerDeleter del = nullptr) = 0;
        virtual Pipeline &insertAfter(const string &target, const string &name, T *, HandlerDeleter del = nullptr) = 0;

        virtual Pipeline &remove(const string &name) = 0;
    };

}
