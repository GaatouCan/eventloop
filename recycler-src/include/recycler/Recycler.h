#pragma once

#include "recycler.export.h"

#include <thread>

namespace uranus::recycler {

    class Recyclable;

    class RECYCLER_API Recycler {

    protected:
        Recycler();
        virtual ~Recycler();

    public:
        Recyclable *Acquire();
        void Recycle(std::thread::id tid, Recyclable *ptr);
    };

}
