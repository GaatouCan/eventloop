#pragma once

#include "BaseRecycler.h"
#include "FinallyScope.h"

namespace uranus {

    class COMMON_API Recyclable {

        template<class T>
        requires std::derived_from<T, Recyclable>
        friend class Recycler;

    public:
        Recyclable();
        virtual ~Recyclable();

        virtual void Recycle() = 0;

        template<class T, class Fn>
        void Use(Fn &&fn) {
            static_assert(std::derived_from<T, Recyclable>);

            auto guard = FinallyScope([&] {
                this->Recycle();
            });

            std::invoke(std::forward<Fn>(fn), dynamic_cast<T *>(this));
        }

    protected:
        virtual void Initial() = 0;
    };
}