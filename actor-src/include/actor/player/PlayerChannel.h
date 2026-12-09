#pragma once

#include "actor/Package.h"
#include "actor/ServerModule.h"

#include <network/ServerChannelAdapter.h>


namespace uranus::actor::player {

    using network::ServerChannelAdapter;
    using network::TcpSocket;
    using PackageUnique = Package::PackageUnique;

    class ACTOR_API PlayerChannel final : public ServerChannelAdapter<Package> {

    public:
        PlayerChannel(TcpSocket &&socket, GameWorld *world);
        ~PlayerChannel() override;

        [[nodiscard]] GameWorld *getWorld() const noexcept { return world_; }
        [[nodiscard]] ServerModule *getModule(const std::string &name) const;

        template<class T>
        requires std::derived_from<T, ServerModule>
        [[nodiscard]] T *getModuleT(const std::string &name) const;

    private:
        GameWorld * const world_;
    };

    template<class T>
    requires std::derived_from<T, ServerModule>
    T *PlayerChannel::getModuleT(const std::string &name) const {
        auto *res = this->getModule(name);
        return res == nullptr ? nullptr : dynamic_cast<T *>(res);
    }
}
