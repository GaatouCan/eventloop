#pragma once

#include "runtime/runtime.export.h"

#include <actor/DataAsset.h>
#include <yaml-cpp/node/node.h>

using uranus::actor::DataAsset;
using std::string;

namespace uranus::runtime {
    class RUNTIME_API ServiceLaunchConfig : public DataAsset {
    public:
        ServiceLaunchConfig();
        ~ServiceLaunchConfig() override;

        [[nodiscard]] DataAsset * clone() const override;

    public:
        YAML::Node config_;
    };
}