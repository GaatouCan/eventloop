#pragma once

#include "common/AttributeMap.h"

#include <shared_mutex>
#include <absl/container/flat_hash_map.h>


namespace uranus::common {

    class COMMON_API DefaultAttributeMap : public virtual AttributeMap {

    protected:
        [[nodiscard]] std::optional<std::any> findAttr(int id) const override;
        [[nodiscard]] bool checkAttr(int id) const override;
        void assignAttr(int id, const std::any &val) override;
        bool eraseAttr(int id) override;

    private:
        mutable std::shared_mutex attrMutex_;
        absl::flat_hash_map<int, std::any> attrs_;
    };
}
