#pragma once

#include "common/IdentFactory.h"

namespace uranus {

    template<class T>
    class AttributeKey final {

        friend class AttributeMap;

    public:
        AttributeKey();
        ~AttributeKey() = default;

    public:
        using type = std::remove_cvref_t<T>;

    private:
        const int id_;
    };

    template<class T>
    AttributeKey<T>::AttributeKey()
        : id_(IdentFactory<int>::Instance().AcquireID()) {
    }
}
