#pragma once

#include "actor/actor.export.h"

#include <system_error>
#include <type_traits>


namespace uranus::actor {

    using std::error_code;

    enum class ActorErrorCode {
        kInboundOperateNotSupported = 1,
        kOutboundOperateNotSupported,
        kHandlerContextNotFound,
        kHandlerContextCastFailed,
        kRemoteTargetNotFound
    };

    class ACTOR_API ActorErrorCategory : public std::error_category {
    public:
        [[nodiscard]] constexpr const char *name() const noexcept override {
            return "ActorErrorCategory";
        }

        [[nodiscard]] std::string message(int val) const override;
        static const std::error_category &category() noexcept;
    };

    inline error_code make_error_code(ActorErrorCode ec) noexcept {
        return {static_cast<int>(ec), ActorErrorCategory::category()};
    }
}

template<>
struct std::is_error_code_enum<uranus::actor::ActorErrorCode> : true_type {};
