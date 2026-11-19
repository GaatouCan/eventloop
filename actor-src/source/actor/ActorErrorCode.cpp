#include "actor/ActorErrorCode.h"

namespace uranus::actor {

    const std::error_category &ActorErrorCategory::category() noexcept {
        static ActorErrorCategory instance;
        return instance;
    }

    std::string ActorErrorCategory::message(int val) const {
        switch (static_cast<ActorErrorCode>(val)) {
            case ActorErrorCode::kInboundOperateNotSupported:
                return "Inbound operation not supported";
            case ActorErrorCode::kOutboundOperateNotSupported:
                return "Outbound operation not supported";
            case ActorErrorCode::kHandlerContextNotFound:
                return "Handler context not found";
            case ActorErrorCode::kHandlerContextCastFailed:
                return "Handler context cast failed";
            case ActorErrorCode::kRemoteTargetNotFound:
                return "Remote target not found";
        }
        return "Unknown actor error";
    }
}
