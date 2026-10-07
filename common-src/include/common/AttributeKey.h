#pragma once

#include "common.export.h"
#include "common/IdentFactory.h"
#include "common/Singleton.h"

namespace uranus {

    namespace detail {
        class COMMON_API AttributeKeyIdentFactory final : public IdentFactory<int>, public Singleton<AttributeKeyIdentFactory> {

            friend class Singleton;

            AttributeKeyIdentFactory();
            ~AttributeKeyIdentFactory() override;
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
        : id_(detail::AttributeKeyIdentFactory::Instance().AcquireID()) {
    }
}
