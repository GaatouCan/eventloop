#pragma once

#include "common/common.export.h"
#include "common/IdentFactory.h"

namespace uranus::common {

    namespace detail {
        class COMMON_API AttributeKeyIdentFactory final : public IdentFactory<int> {

            AttributeKeyIdentFactory();
            ~AttributeKeyIdentFactory() override;

        public:
            static AttributeKeyIdentFactory *instance();
        };
    }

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
        : id_(detail::AttributeKeyIdentFactory::instance()->acquireID()) {
    }
}
