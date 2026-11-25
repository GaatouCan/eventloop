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

    void PipelineHandlerFactory::registerPipelineHandler(const string &name, const HandlerCreator &ctor, const HandlerDeleter &del) {
        if (name.empty())
            return;

        if (ctor == nullptr || del == nullptr)
            return;

        lock_guard lock(mutex_);
        if (handlers_.contains(name))
            return;

        handlers_.insert_or_assign(name, HandlerNode{
            .creator = ctor,
            .deleter = del
        });
    }

    void PipelineHandlerFactory::destroy(const string &name, PipelineHandler *ptr) const {
        if (ptr == nullptr)
            return;

        if (name.empty()) {
            delete ptr;
            return;
        }

        HandlerDeleter del;

        {
            shared_lock lock(mutex_);
            const auto it = handlers_.find(name);
            del = it->second.deleter;
        }

        if (del == nullptr) {
            delete ptr;
            return;
        }

        std::invoke(del, ptr);
    }
}
