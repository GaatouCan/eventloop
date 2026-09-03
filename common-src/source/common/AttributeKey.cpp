#include "common/AttributeKey.h"

namespace uranus {
    namespace attribute {
        namespace detail {
            BaseAttributeKey::BaseAttributeKey(int id)
                : id_(id) {
            }

            BaseAttributeKey::~BaseAttributeKey() = default;
        }
    }
}
