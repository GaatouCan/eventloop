#include "runtime/login/LoginAuth.h"

namespace uranus::runtime {
    LoginAuth::LoginAuth(GameWorld *world)
        : ServerModule(world) {
    }

    LoginAuth::~LoginAuth() {
    }
}
