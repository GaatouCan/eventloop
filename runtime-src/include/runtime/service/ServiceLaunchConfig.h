#pragma once

#include "runtime/runtime.export.h"

#include <absl/container/flat_hash_map.h>
#include <actor/DataAsset.h>

using uranus::actor::DataAsset;
using absl::flat_hash_map;
using std::string;

namespace uranus::runtime {
    class RUNTIME_API ServiceLaunchConfig : public DataAsset {
    public:
        ServiceLaunchConfig();
        ~ServiceLaunchConfig() override;

        [[nodiscard]] DataAsset * clone() const override;

    public:
        flat_hash_map<string, string> config_;
    };
}