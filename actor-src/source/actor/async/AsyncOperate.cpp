#include "actor/async/AsyncOperate.h"
#include "actor/async/AsyncErrorCode.h"

namespace uranus::actor::async {
    std::string AsyncActorShellErrorCategory::message(int val) const {
        switch (static_cast<AsyncErrorCode>(val)) {
            case AsyncErrorCode::kIdentAllocateFailed:
                return "Shell failed to allocate identify";
            case AsyncErrorCode::kOperationCanceled:
                return "Operation canceled";
            case AsyncErrorCode::kShellShutdown:
                return "Actor shell has shutdown";
            case AsyncErrorCode::kTimeout:
                return "Timeout";
        }
        return "";
    }

    AsyncOperate::AsyncOperate() {
    }

    AsyncOperate::~AsyncOperate() = default;
}
