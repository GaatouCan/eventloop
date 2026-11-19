#pragma once

#include "runtime/runtime.export.h"

#include <system_error>
#include <type_traits>

namespace uranus::runtime {
    using std::error_code;

    enum class ServiceErrorCode {
        kServiceShellNotFound = 1,
        kInvaildServiceID,
        kNotSupportedTarget,
        kRemoteTargetNotFound,
    };

    class RUNTIME_API ServiceErrorCategory : public std::error_category {
    public:
        [[nodiscard]] constexpr const char *name() const noexcept override {
            return "ServiceErrorCategory";
        }

        [[nodiscard]] std::string message(int val) const override;
        static const std::error_category &category() noexcept;
    };

    inline error_code make_error_code(ServiceErrorCode ec) noexcept {
        return {static_cast<int>(ec), ServiceErrorCategory::category()};
    }
}

template<>
struct std::is_error_code_enum<uranus::runtime::ServiceErrorCode> : true_type {};
