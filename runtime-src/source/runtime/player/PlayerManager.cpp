#include "runtime/player/PlayerManager.h"

#include <spdlog/spdlog.h>
#include <common/utils.h>

namespace uranus::runtime {

    namespace fs = std::filesystem;

    static constexpr auto kPlayerLibraryDirectory = "player";

    PlayerManager::PlayerManager(GameWorld *world)
        : ServerModule(world) {
    }

    PlayerManager::~PlayerManager() {
    }

    void PlayerManager::RegisterPlayer(PlayerCreator &&ctor) {
        creator_ = std::move(ctor);
    }

    void PlayerManager::OnStart() {
        if (creator_ == nullptr) {
            const auto dir = utils::GetExecutableDirectory() / kPlayerLibraryDirectory;
            if (!fs::exists(dir)) {
                fs::create_directories(dir);
            }

            // Like: xxx/player/player.dll
            const auto path = dir / (std::string("player") + utils::kDynamicLibraryExtension);
            lib_ = SharedLibrary(path);
            if (!lib_) {
                SPDLOG_ERROR("Could not found player library, dir:{}", path.string());
                exit(-1);
            }
            auto ctor = lib_.GetSymbol<CreatorPointer>("CreatePlayer");
            auto dtor = lib_.GetSymbol<DeleterPointer>("DestroyPlayer");

            if (ctor == nullptr || dtor == nullptr) {
                SPDLOG_ERROR("Could not find player creator, dir:{}", path.string());
                exit(-1);
            }

            creator_ = ctor;
            deleter_ = dtor;

            SPDLOG_INFO("Load player library from path: {}", path.string());
        }
    }

    void PlayerManager::OnTerminate() {
    }

    PlayerManager::PlayerHandle PlayerManager::CreatePlayer(ActorContext *ctx) {
        auto *plr = std::invoke(creator_, ctx);
        return { plr, [this](BasePlayer *ptr) {
            if (auto *temp = dynamic_cast<BasePlayer *>(ptr)) {
                if (deleter_ != nullptr) {
                    std::invoke(deleter_, temp);
                    return;
                }
            }
            delete ptr;
        }};
    }
}
