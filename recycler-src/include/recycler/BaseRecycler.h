#pragma once

#include "recycler.export.h"

#include <common/noncopy.h>


namespace uranus::recycler {

    class RECYCLER_API BaseRecycler {

    protected:
        BaseRecycler();
        virtual ~BaseRecycler();

    public:
        DISABLE_COPY(BaseRecycler);
    };
}
