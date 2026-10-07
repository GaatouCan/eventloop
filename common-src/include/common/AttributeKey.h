#pragma once

#include "common.export.h"
#include "common/IdentFactory.h"

namespace uranus {

    namespace detail {
        class COMMON_API AttributeKeyIdentFactory : public IdentFactory<int> {

            AttributeKeyIdentFactory();
            ~AttributeKeyIdentFactory() override;

        protected:
            [[nodiscard]] bool IsInitial() const noexcept override;
            void Initial() override;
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
