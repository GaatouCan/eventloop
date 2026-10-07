#include "AttributeKey.h"

namespace uranus::detail {
    AttributeKeyIdentFactory::AttributeKeyIdentFactory() = default;
    AttributeKeyIdentFactory::~AttributeKeyIdentFactory() = default;

    bool AttributeKeyIdentFactory::IsInitial() const noexcept {
        return true;
    }

    void AttributeKeyIdentFactory::Initial() {

    }
}