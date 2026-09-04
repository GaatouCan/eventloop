#pragma once

#include "common/AttributeMap.h"

#include <shared_mutex>
#include <absl/container/flat_hash_map.h>


namespace uranus {

    class COMMON_API DefaultAttributeMap : public virtual AttributeMap {

    protected:
        [[nodiscard]] std::optional<std::any> FindAttribute(int id) const override;
        [[nodiscard]] bool CheckAttribute(int id) const override;
        void AssignAttribute(int id, const std::any &val) override;
        bool EraseAttribute(int id) override;

    private:
        mutable std::shared_mutex attr_mtx_;
        absl::flat_hash_map<int, std::any> attrs_;
    };
}
