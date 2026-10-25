#include "actor/CoroutineResult.h"

#include <string>

namespace uranus::actor {

    class CoroutineErrorCategory final : public std::error_category {

    public:
        [[nodiscard]] const char *name() const noexcept override {
            return "actor.coroutine";
        }

        [[nodiscard]] std::string message(const int value) const override {
            switch (static_cast<CoroutineErrc>(value)) {
                case CoroutineErrc::kSuccess:       return "success";
                case CoroutineErrc::kCancelled:     return "timer cancelled";
                case CoroutineErrc::kTimeout:       return "request timeout";
                case CoroutineErrc::kTerminated:    return "actor shell terminated";
                default: return "unknown coroutine error";
            }
        }
    };

    const std::error_category &CoroutineCategory() {
        static const CoroutineErrorCategory category;
        return category;
    }

    std::error_code make_error_code(CoroutineErrc errc) {
        return {static_cast<int>(errc), CoroutineCategory()};
    }
}
