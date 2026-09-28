#pragma once

#include "runtime.export.h"

#include <actor/Package.h>
#include <actor/ServerModule.h>
#include <network/ServerChannelAdapter.h>

namespace uranus::runtime {

    using network::ServerChannelAdapter;
    using network::TcpSocket;
    using actor::Package;
    using actor::GameWorld;
    using actor::ServerModule;
    using PackageUnique = Package::PackageUnique;

    class Gateway;

    class RUNTIME_API PlayerChannel final : public ServerChannelAdapter<Package> {

    public:
        PlayerChannel(TcpSocket &&socket, Gateway *gateway);
        ~PlayerChannel() override;

        [[nodiscard]] Gateway *GetGateway() const noexcept { return gateway_; }
        [[nodiscard]] GameWorld *GetWorld() const;
        [[nodiscard]] ServerModule *GetModule(const std::string &name) const;

        template<class T>
        requires std::derived_from<T, ServerModule>
        [[nodiscard]] T *GetModuleT(const std::string &name) const;

    private:
        Gateway * const gateway_;
    };

    template<class T>
    requires std::derived_from<T, ServerModule>
    T *PlayerChannel::GetModuleT(const std::string &name) const {
        auto *res = this->GetModule(name);
        return res == nullptr ? nullptr : dynamic_cast<T *>(res);
    }
}
