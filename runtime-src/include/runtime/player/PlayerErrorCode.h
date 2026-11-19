#pragma once

#include "runtime/runtime.export.h"

#include <system_error>
#include <type_traits>

namespace uranus::runtime {
    using std::error_code;

    enum class PlayerErrorCode {
        kPlayerShellNotFound = 1,
        kInvaildPlayerID,
        kNotSupportedTarget,
        kRemoteTargetNotFound,
    };

    class RUNTIME_API PlayerErrorCategory : public std::error_category {
    public:
        [[nodiscard]] constexpr const char *name() const noexcept override {
            return "PlayerErrorCategory";
        }

        [[nodiscard]] std::string message(int val) const override;
        static const std::error_category &category() noexcept;
    };

    inline error_code make_error_code(PlayerErrorCode ec) noexcept {
        return {static_cast<int>(ec), PlayerErrorCategory::category()};
    }
}

template<>
struct std::is_error_code_enum<uranus::runtime::PlayerErrorCode> : true_type {};