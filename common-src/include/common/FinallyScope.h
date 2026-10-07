#pragma once

#include <functional>
#include <utility>

namespace uranus {

    template<typename Func>
    class FinallyScope final {
    public:
        FinallyScope() = delete;

        explicit FinallyScope(Func &&func)
            : func_(std::move(func)),
              active_(true) {
        }

        ~FinallyScope() {
            if (active_) {
                std::invoke(func_);
            }
        }

        void Release() {
            active_ = false;
        }

    private:
        Func func_;
        bool active_;
    };
}
