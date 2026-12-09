#pragma once

#include "actor/actor.export.h"

#include <system_error>
#include <type_traits>

namespace uranus::actor {

    using std::error_code;

    enum class CodecErrorCode {
        kReadPayloadLength = 1,
        kReadPayloadTooLong,
        kWriteHeaderLength,
        kWritePayloadLength,
    };

    class ACTOR_API PackageCodecErrorCategory : public std::error_category {
    public:
        [[nodiscard]] constexpr const char *name() const noexcept override {
            return "PackageCodecErrorCategory";
        }

        [[nodiscard]] std::string message(int val) const override;

        static const std::error_category &category() noexcept {
            static PackageCodecErrorCategory _inst;
            return _inst;
        }
    };

    inline error_code make_error_code(CodecErrorCode ec) noexcept {
        return { static_cast<int>(ec), PackageCodecErrorCategory::category() };
    }
}

template<>
struct std::is_error_code_enum<uranus::actor::CodecErrorCode> : true_type {};
