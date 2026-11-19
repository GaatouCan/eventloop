#include "actor/PackageCodec.h"
#include "actor/CodecErrorCode.h"

#include <network/AbstractChannel.h>
#include <network/ChannelHandlerContext.h>

#include <asio/read.hpp>
#include <asio/write.hpp>

#if defined(_WIN32) || defined(_WIN64)
#include <winsock2.h>
#elifdef __APPLE__

#elifdef __linux__
#include <arpa/inet.h>
#endif

namespace uranus::actor {

    namespace {
        struct PackageHeader {
            int64_t id = 0;
            size_t length = 0;
        };
    }

    static constexpr auto kPackageHeaderSize = sizeof(PackageHeader);
    static constexpr int kMaxPayloadLength = 1024 * 1024;

    awaitable<tuple<error_code, PackageUnique>> PackageCodec::decode(ChannelHandlerContext<Package> *ctx) {
        auto *socket = ctx->socket();
        PackageHeader header;

        auto exec = co_await asio::this_coro::executor;

        // Read header
        {
            if (const auto [ec, len] = co_await asio::async_read(*socket, asio::buffer(&header, kPackageHeaderSize)); ec) {
                co_return make_tuple(ec, nullptr);
            }

#if defined(_WIN32) || defined(_WIN64) || defined(__APPLE__)
            header.id       = static_cast<int64_t>(ntohll(header.id));
            header.length   = static_cast<int64_t>(ntohll(header.length));
#else
            header.id       = static_cast<int64_t>(be64toh(header.id));
            header.length   = static_cast<int64_t>(be64toh(header.length));
#endif
        }

        auto pkg = Package::getUnique();

        pkg->id_ = header.id;

        if (header.length > 0) {
            if (header.length > kMaxPayloadLength) {
                co_return make_tuple(CodecErrorCode::kReadPayloadTooLong, nullptr);
            }

            pkg->payload_.resize(header.length);
            const auto [ec, len] = co_await asio::async_read(*socket, asio::buffer(pkg->payload_));

            if (ec) {
                co_return make_tuple(ec, nullptr);
            }

            if (len != header.length) {
                co_return make_tuple(CodecErrorCode::kReadPayloadLength, nullptr);
            }
        }

        co_return make_tuple(error_code{}, std::move(pkg));
    }

    awaitable<tuple<error_code>> PackageCodec::encode(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) {
        auto *socket = ctx->socket();

        if (pkg == nullptr)
            co_return make_tuple(error_code{});

        if (pkg->payload_.size() > kMaxPayloadLength) {
            co_return make_tuple(CodecErrorCode::kReadPayloadTooLong);
        }

        PackageHeader header;

#if defined(_WIN32) || defined(_WIN64) || defined(__APPLE__)
        header.id       = static_cast<int64_t>(htonll(pkg->id_));
        header.length   = static_cast<int64_t>(htonll(pkg->payload_.size()));
#else
        header.id       = static_cast<int64_t>(htobe64(pkg->id_));
        header.length   = static_cast<int64_t>(htobe64(pkg->payload_.size()));
#endif

        if (pkg->payload_.empty()) {
            const auto [ec, len] = co_await asio::async_write(*socket, asio::buffer(&header, kPackageHeaderSize));

            if (ec)
                co_return ec;

            if (len != kPackageHeaderSize) {
                co_return make_tuple(CodecErrorCode::kWriteHeaderLength);
            }

            co_return make_tuple(error_code{});
        }

        const auto buffers = {
            asio::buffer(&header, kPackageHeaderSize),
            asio::buffer(pkg->payload_),
        };

        const auto payload_length = pkg->payload_.size();
        const auto [ec, len] = co_await asio::async_write(*socket, buffers);

        if (ec) {
            co_return ec;
        }

        if (len != kPackageHeaderSize + payload_length) {
            co_return make_tuple(CodecErrorCode::kWritePayloadLength);
        }

        co_return make_tuple(error_code{});
    }

    std::string PackageCodecErrorCategory::message(int val) const {
        switch (static_cast<CodecErrorCode>(val)) {
            case CodecErrorCode::kReadPayloadLength:
                return "Payload's length incorrect while reading package";
            case CodecErrorCode::kReadPayloadTooLong:
                return "Payload tooLong";
            case CodecErrorCode::kWriteHeaderLength:
                return "Writing bytes header's length incorrect";
            case CodecErrorCode::kWritePayloadLength:
                return "Writing payload's length incorrect";
        }
        return "";
    }
}
