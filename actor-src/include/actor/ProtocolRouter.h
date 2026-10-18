#pragma once

#include "BaseActor.h"
#include "Package.h"

#include <absl/container/flat_hash_map.h>
#include <common/noncopy.h>

namespace uranus::actor {

    using absl::flat_hash_map;
    using PackageUnique = Package::PackageUnique;

    template<ActorType Type>
    class ProtocolRouter final {

    public:
        using PackageHandler = void(*)(Type *, int32_t, int64_t, Package *);
        using RequestHandler = PackageUnique(*)(Type *, int32_t, int64_t, Package *);

        ProtocolRouter();
        ~ProtocolRouter();

        DISABLE_COPY_MOVE(ProtocolRouter)

        void RegisterProtocol(int64_t proto, PackageHandler handler);
        void RegisterProtocol(int64_t proto, RequestHandler handler);

        PackageHandler FindPackageHandler(int64_t proto);
        RequestHandler FindRequestHandler(int64_t proto);

    private:
        flat_hash_map<int64_t, PackageHandler> pkg_map_;
        flat_hash_map<int64_t, RequestHandler> req_map_;
    };

    template<ActorType Type>
    void ProtocolRouter<Type>::RegisterProtocol(int64_t proto, PackageHandler handler) {
        pkg_map_.insert_or_assign(proto, handler);
    }

    template<ActorType Type>
    void ProtocolRouter<Type>::RegisterProtocol(int64_t proto, RequestHandler handler) {
        req_map_.insert_or_assign(proto, handler);
    }

    template<ActorType Type>
    ProtocolRouter<Type>::PackageHandler ProtocolRouter<Type>::FindPackageHandler(int64_t proto) {
        const auto it = pkg_map_.find(proto);
        return it != pkg_map_.end() ? it->second : nullptr;
    }

    template<ActorType Type>
    ProtocolRouter<Type>::RequestHandler ProtocolRouter<Type>::FindRequestHandler(int64_t proto) {
        const auto it = req_map_.find(proto);
        return it != req_map_.end() ? it->second : nullptr;
    }

    template<ActorType Type>
    ProtocolRouter<Type>::ProtocolRouter() = default;

    template<ActorType Type>
    ProtocolRouter<Type>::~ProtocolRouter() = default;
}
