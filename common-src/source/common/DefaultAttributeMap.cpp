#include "common/DefaultAttributeMap.h"

namespace uranus {
    std::optional<std::any> DefaultAttributeMap::FindAttribute(const int id) const {
        std::shared_lock lock{attr_mtx_};
        const auto it = attrs_.find(id);
        if (it == attrs_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    void DefaultAttributeMap::AssignAttribute(const int id, const std::any &val) {
        std::unique_lock lock{attr_mtx_};
        attrs_[id] = val;
    }

    bool DefaultAttributeMap::CheckAttribute(const int id) const {
        std::shared_lock lock{attr_mtx_};
        return attrs_.find(id) != attrs_.end();
    }

    bool DefaultAttributeMap::EraseAttribute(const int id) {
        std::unique_lock lock{attr_mtx_};
        return attrs_.erase(id) > 0;
    }
}
