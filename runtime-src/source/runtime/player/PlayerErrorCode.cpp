#include "runtime/player/PlayerErrorCode.h"

namespace uranus::runtime {

    const std::error_category &PlayerErrorCategory::category() noexcept {
        static PlayerErrorCategory instance;
        return instance;
    }

    std::string PlayerErrorCategory::message(int val) const {
        switch (static_cast<PlayerErrorCode>(val)) {
            case PlayerErrorCode::kPlayerShellNotFound:
                return "Player shell not found";
            case PlayerErrorCode::kInvaildPlayerID:
                return "Invalid player ID";
            case PlayerErrorCode::kNotSupportedTarget:
                return "Unsupported request target";
            case PlayerErrorCode::kRemoteTargetNotFound:
                return "Remote target not found";
        }
        return "Unknown player error";
    }
}
