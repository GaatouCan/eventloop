#pragma once

#include "actor/Package.h"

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

    protected:
        awaitable<tuple<error_code, PackageUnique>> decode(ChannelHandlerContext<Package> *ctx) override;
        awaitable<tuple<error_code>> encode(ChannelHandlerContext<Package> *ctx, PackageUnique &&pkg) override;
    };
}
