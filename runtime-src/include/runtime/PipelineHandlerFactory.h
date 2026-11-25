#pragma once

#include "runtime/runtime.export.h"

#include <functional>
#include <mutex>
#include <shared_mutex>
#include <absl/container/flat_hash_map.h>
#include <common/noncopy.h>
#include <pipeline/PipelineHandler.h>

namespace uranus::runtime {

    using absl::flat_hash_map;
    using std::function;
    using std::shared_mutex;
    using std::shared_lock;
    using std::unique_lock;
    using std::lock_guard;
    using std::string;
    using pipeline::PipelineHandler;
    using pipeline::PipelineHandlerType;

    class RUNTIME_API PipelineHandlerFactory final {

        PipelineHandlerFactory();
        ~PipelineHandlerFactory();

        using HandlerCreator = function<PipelineHandler *()>;
        using HandlerDeleter = function<void(PipelineHandler *)>;

        struct HandlerNode final {
            HandlerCreator creator;
            HandlerDeleter deleter;
        };

        template<PipelineHandlerType Type = PipelineHandler>
        struct CreateResult final {
            Type *ptr = nullptr;
            HandlerDeleter del = nullptr;
        };

    public:
        DISABLE_COPY_MOVE(PipelineHandlerFactory)

        static PipelineHandlerFactory &instance();

        void registerPipelineHandler(const string &name, const HandlerCreator &ctor, const HandlerDeleter &del);

        template<PipelineHandlerType Type>
        void registerPipelineHandler(const string &name);

        template<PipelineHandlerType Type = PipelineHandler>
        CreateResult<Type> create(const string &name) const;

        void destroy(const string &name, PipelineHandler *ptr) const;

    private:
        mutable shared_mutex mutex_;
        flat_hash_map<string, HandlerNode> handlers_;
    };

    template<PipelineHandlerType Type>
    void PipelineHandlerFactory::registerPipelineHandler(const string &name) {
        this->registerPipelineHandler(name, [] -> PipelineHandler * {
            return new Type();
        }, std::default_delete<PipelineHandler>());
    }

    template<PipelineHandlerType Type>
    PipelineHandlerFactory::CreateResult<Type> PipelineHandlerFactory::create(const string &name) const {
        if (name.empty())
            return {};

        HandlerCreator ctor;
        HandlerDeleter del;

        {
            shared_lock lock(mutex_);
            const auto it = handlers_.find(name);
            if (it == handlers_.end())
                return {};

            ctor = it->second.creator;
            del = it->second.deleter;
        }

        auto *raw = std::invoke(ctor);

        CreateResult<Type> result;
        result.ptr = dynamic_cast<Type *>(raw);
        result.del = del;

        if (result.ptr == nullptr) {
            delete raw;
            return {};
        }

        return result;
    }
}
