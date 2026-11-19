#include "common/AttributeKey.h"

namespace uranus::common::detail {
    AttributeKeyIdentFactory::AttributeKeyIdentFactory() = default;
    AttributeKeyIdentFactory::~AttributeKeyIdentFactory() = default;

    AttributeKeyIdentFactory *AttributeKeyIdentFactory::instance() {
        static auto *inst = new AttributeKeyIdentFactory();
        return inst;
    }
}
