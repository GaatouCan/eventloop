#pragma once

#include "common/common.export.h"

#include <common/noncopy.h>


namespace uranus::common {

    class COMMON_API BaseRecycler {

    protected:
        BaseRecycler();
        virtual ~BaseRecycler();

    public:
        DISABLE_COPY(BaseRecycler);
    };
}
