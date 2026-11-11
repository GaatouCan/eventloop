#pragma once

#include "Package.h"

#include <network/MessageCodec.h>

namespace uranus::actor {

    using asio::awaitable;
    using std::tuple;
    using std::make_tuple;
    using std::error_code;

    using network::MessageCodec;
    using network::ChannelHandlerContext;
    using PackageUnique = Package::PackageUnique;

    class ACTOR_API PackageCodec final : public MessageCodec<Package> {

    public:
        enum class ErrorCode {
            kReadPayloadLength = 1,
            kReadPayloadTooLong,
            kWriteHeaderLength,
            kWritePayloadLength,
        };

    protected:
        awaitable<tuple<error_code, PackageUnique>> decode(ChannelHandlerContext<Package> *ctx) override;
        awaitable<tuple<error_code>> encode(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) override;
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

    inline std::error_code make_error_code(PackageCodec::ErrorCode ec) noexcept {
        return { static_cast<int>(ec), PackageCodecErrorCategory::category() };
    }
}

template<>
struct std::is_error_code_enum<uranus::actor::PackageCodec::ErrorCode> : true_type {};
