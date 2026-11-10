#include "runtime/player/PlayerManager.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/config/ConfigManager.h"
#include "runtime/player/PlayerInboundHandler.h"
#include "runtime/player/PlayerOutboundHandler.h"

#include <actor/async/AsyncInboundHandler.h>
#include <actor/player/PlayerChannel.h>

#include <common/utils.h>
#include <spdlog/spdlog.h>

namespace uranus::runtime {

    using actor::kPlayerIDKey;
    using actor::kInvalidPlayerID;
    using actor::async::AsyncInboundHandler;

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
            try {
                lib_ = SharedLibrary(path);

                auto ctor = lib_.GetSymbol<CreatorPointer>("CreatePlayer");
                auto dtor = lib_.GetSymbol<DeleterPointer>("DestroyPlayer");

                if (ctor == nullptr || dtor == nullptr) {
                    SPDLOG_CRITICAL("Could not find player creator, dir:{}", path.string());
                    exit(-1);
                }

                creator_ = ctor;
                deleter_ = dtor;

                SPDLOG_INFO("Load player library from path: {}", path.string());
            } catch (std::exception &e) {
                SPDLOG_CRITICAL("Failed to load player library : {}", e.what());
                exit(-1);
            }
        }
    }

    void PlayerManager::OnTerminate() {
    }

    bool PlayerManager::TryRebindChannel(const PlayerID &pid, const shared_ptr<PlayerChannel> &ch) const {
        if (!GetWorld()->IsRunning())
            return false;

        const auto shell = Find(pid);
        if (shell == nullptr)
            return false;

        if (ch == nullptr) {
            shell->RebindChannel(ch);
            return true;
        }

        const auto exist = ch->Attribute(kPlayerIDKey).value_or(kInvalidPlayerID);
        if (exist == kInvalidPlayerID)
            return false;

        if (exist != pid)
            return false;

        shell->RebindChannel(ch);
        return true;
    }

    void PlayerManager::EmplacePlayer(const shared_ptr<PlayerChannel> &ch, DataAsset *data) {
        if (!GetWorld()->IsRunning())
            return;

        if (ch == nullptr)
            return;

        const auto pid = ch->Attribute(kPlayerIDKey).value_or(kInvalidPlayerID);
        if (pid == kInvalidPlayerID)
            return;

        // Check player id
        if (const auto *cfg = GET_MODULE(ch, ConfigManager)) {
            if (cfg->GetServerID() != pid.server_id) {
                return;
            }
        }

        unique_lock lock{mtx_};

        if (const auto it = plrs_.find(pid); it != plrs_.end()) {
            if (const auto shell = it->second; shell != nullptr && !shell->IsTerminated()) {
                lock.unlock();

                shell->RebindChannel(ch);
                SPDLOG_INFO("Player[{}] rebind to client[{}:{}]", pid, ch->GetRemoteAddress().to_string(), ch->GetRemotePort());

                return;
            }
        }

        auto *world = dynamic_cast<GameWorldEngine *>(GetWorld());
        const auto shell = world->BuildExecutor<GameWorld, PlayerShell>();

        shell->GetPipeline()->PushBack("timer", new AsyncInboundHandler())
                .PushBack("inbound", new PlayerInboundHandler())
                .PushBack("outbound", new PlayerOutboundHandler());

        SPDLOG_INFO("Player[{}] cell created", pid);

        auto plr = CreatePlayer(shell.get());
        if (plr == nullptr) {
            SPDLOG_CRITICAL("Failed to create player instance");
            return;
        }
        SPDLOG_INFO("Player[{}] instance created", pid);

        plrs_.insert_or_assign(pid, shell);
        SPDLOG_INFO("Add player[{}] to PlayerManager", pid);

        lock.unlock();

        // Bind player instance to PlayerShell
        shell->InitialPlayer(ch, pid, std::move(plr), data);
        shell->Start();
        SPDLOG_INFO("Player[{}] instance started", pid);
    }

    void PlayerManager::RemovePlayer(const PlayerID &pid) {
        if (!GetWorld()->IsRunning())
            return;

        shared_ptr<PlayerShell> shell;

        {
            unique_lock lock{mtx_};

            if (const auto it = plrs_.find(pid); it != plrs_.end()) {
                shell = it->second;
                plrs_.erase(it);
            }
        }

        if (shell != nullptr) {
            SPDLOG_INFO("Remove player[{}]", pid);
            shell->Shutdown();
        }
    }

    shared_ptr<PlayerShell> PlayerManager::Find(const PlayerID &pid) const {
        if (!GetWorld()->IsRunning())
            return nullptr;

        shared_lock lock{mtx_};
        const auto it = plrs_.find(pid);
        if (it == plrs_.end())
            return nullptr;

        if (auto res = it->second; res != nullptr && res->IsRunning())
            return res;

        return nullptr;
    }

    PlayerManager::PlayerHandle PlayerManager::CreatePlayer(ActorContext *ctx) {
        auto *plr = std::invoke(creator_, ctx);
        return {
            plr, [this](actor::BaseActor *ptr) {
                if (auto *temp = dynamic_cast<BasePlayer *>(ptr)) {
                    if (deleter_ != nullptr) {
                        std::invoke(deleter_, temp);
                        return;
                    }
                }
                delete ptr;
            }
        };
    }
}
