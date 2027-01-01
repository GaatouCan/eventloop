#include "runtime/service/ServiceLaunchConfig.h"

namespace uranus::runtime {
    ServiceLaunchConfig::ServiceLaunchConfig() = default;
    ServiceLaunchConfig::~ServiceLaunchConfig() = default;

    DataAsset *ServiceLaunchConfig::clone() const {
        auto *res =  new ServiceLaunchConfig();
        res->config_ = config_;
        return res;
    }
}
