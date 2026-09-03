#pragma once

#include "common/common.export.h"
#include "common/Singleton.h"

namespace uranus {
    namespace attribute {
        namespace detail {
            class COMMON_API BaseAttributeKey {

            public:
                explicit BaseAttributeKey(int id);
                virtual ~BaseAttributeKey();

            private:
                const int id_;
            };

            class COMMON_API AttributeKeyPool final : public Singleton<AttributeKeyPool> {

                friend class Singleton;

            public:

            };
        }
    }
}
