#pragma once

namespace uranus::runtime {
    enum class LoginProtocol: int {
        kLoginRequest = 1001,
        kLoginSuccess = 1002,
        kLoginFailure = 1003,
        kLoginRepeated = 1004,
        kLoginProcessInfo = 1005,
        kLoginRookieSetup = 1006,
        kLoginRookieInfo = 1007,
        kLogoutRequest = 1008,
        kLogoutResponse = 1009,
        kHeartbeat = 1010,
    };
}
