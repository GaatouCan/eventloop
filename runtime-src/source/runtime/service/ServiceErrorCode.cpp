#include "runtime/service/ServiceErrorCode.h"

namespace uranus::runtime {

    const std::error_category &ServiceErrorCategory::category() noexcept {
        static ServiceErrorCategory instance;
        return instance;
    }

    std::string ServiceErrorCategory::message(int val) const {
        switch (static_cast<ServiceErrorCode>(val)) {
            case ServiceErrorCode::kServiceShellNotFound:
                return "Service shell not found";
            case ServiceErrorCode::kInvaildServiceID:
                return "Invalid service ID";
            case ServiceErrorCode::kNotSupportedTarget:
                return "Unsupported request target";
            case ServiceErrorCode::kRemoteTargetNotFound:
                return "Remote target not found";
        }
        return "Unknown service error";
    }
}
