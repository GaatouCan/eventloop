#include "AttributeKey.h"

namespace uranus::detail {
    AttributeKeyIdentFactory::AttributeKeyIdentFactory() = default;
    AttributeKeyIdentFactory::~AttributeKeyIdentFactory() = default;

    AttributeKeyIdentFactory *AttributeKeyIdentFactory::Instance() {
        static auto *inst = new AttributeKeyIdentFactory();
        return inst;
    }
}
