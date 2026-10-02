#include "runtime/player/PlayerManager.h"

namespace uranus::runtime {
    PlayerManager::PlayerManager(GameWorld *world)
        : ServerModule(world) {
    }

    PlayerManager::~PlayerManager() {
    }

    void PlayerManager::RegisterPlayer(PlayerCreator &&ctor) {
        creator_ = std::move(ctor);
    }

    void PlayerManager::OnStart() {
    }

    void PlayerManager::OnTerminate() {
    }
}
