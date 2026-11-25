#include "runtime/player/PlayerManager.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/PipelineHandlerFactory.h"
#include "runtime/config/ConfigManager.h"
#include "runtime/player/PlayerCommonInboundHandler.h"
#include "runtime/player/PlayerCommonOutboundHandler.h"

#include <actor/ActorCommonInboundHandler.h>
#include <actor/async/AsyncInboundHandler.h>
#include <actor/player/PlayerChannel.h>
#include <common/utils.h>

#include <spdlog/spdlog.h>
#include <yaml-cpp/yaml.h>


namespace uranus::runtime {

    using actor::player::kPlayerIDKey;
    using actor::player::kInvalidPlayerID;
    using actor::ActorShellHandler;
    using actor::ActorCommonInboundHandler;
    using actor::async::AsyncInboundHandler;

    namespace fs = std::filesystem;

    static constexpr auto kPlayerLibraryDirectory = "player";

    PlayerManager::PlayerManager(GameWorld *world)
        : ServerModule(world) {
    }

    PlayerManager::~PlayerManager() {
    }

    void PlayerManager::registerPlayer(PlayerCreator &&ctor) {
        creator_ = std::move(ctor);
    }

    void PlayerManager::onStart() {
        PipelineHandlerFactory::instance().registerPipelineHandler<PlayerCommonInboundHandler>("player.inbound.common");
        PipelineHandlerFactory::instance().registerPipelineHandler<PlayerCommonOutboundHandler>("player.outbound.common");

        if (creator_ == nullptr) {
            const auto dir = common::utils::getExecutableDirectory() / kPlayerLibraryDirectory;
            if (!fs::exists(dir)) {
                fs::create_directories(dir);
            }

            // Like: xxx/player/player.dll
            const auto path = dir / (std::string("player") + common::utils::kDynamicLibraryExtension);
            try {
                lib_ = SharedLibrary(path);

                auto ctor = lib_.getSymbol<CreatorPointer>("CreatePlayer");
                auto dtor = lib_.getSymbol<DeleterPointer>("DestroyPlayer");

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

    void PlayerManager::onTerminate() {
    }

    bool PlayerManager::tryRebindChannel(const PlayerID &pid, const shared_ptr<PlayerChannel> &ch) const {
        if (!getWorld()->isRunning())
            return false;

        const auto shell = findPlayer(pid);
        if (shell == nullptr)
            return false;

        if (ch == nullptr) {
            shell->rebindChannel(ch);
            return true;
        }

        const auto exist = ch->attr(kPlayerIDKey).value_or(kInvalidPlayerID);
        if (exist == kInvalidPlayerID)
            return false;

        if (exist != pid)
            return false;

        shell->rebindChannel(ch);
        return true;
    }

    void PlayerManager::emplacePlayer(const shared_ptr<PlayerChannel> &ch, DataAsset *data) {
        if (!getWorld()->isRunning())
            return;

        if (ch == nullptr)
            return;

        const auto pid = ch->attr(kPlayerIDKey).value_or(kInvalidPlayerID);
        if (pid == kInvalidPlayerID)
            return;

        // Check player id
        const auto *config = GET_MODULE(ch, ConfigManager);
        const auto &cfg = config->getServerConfig();

        if (config->getServerID() != pid.server_id) {
            return;
        }

        unique_lock lock{mtx_};

        if (const auto it = playerMap_.find(pid); it != playerMap_.end()) {
            if (const auto shell = it->second; shell != nullptr && !shell->isTerminated()) {
                lock.unlock();

                shell->rebindChannel(ch);
                SPDLOG_INFO("Player[{}] rebind to client[{}:{}]", pid, ch->getRemoteAddress().to_string(), ch->getRemotePort());

                return;
            }
        }

        auto *world = dynamic_cast<GameWorldEngine *>(getWorld());

        const auto shell = world->buildExecutor<GameWorld, PlayerShell>();
        auto *pipeline = shell->pipeline();

        for (const auto &handler : cfg["player"]["handler"]) {
            const auto name = handler.as<std::string>();
            const auto [ptr, del] = PipelineHandlerFactory::instance().create<ActorShellHandler>(name);
            if (ptr != nullptr) {
                pipeline->pushBack(name, ptr, [del](ActorShellHandler *h) {
                    std::invoke(del, h);
                });
            }
        }

        SPDLOG_INFO("Player[{}] cell created", pid);

        auto plr = createPlayer(shell.get());
        if (plr == nullptr) {
            SPDLOG_CRITICAL("Failed to create player instance");
            return;
        }
        SPDLOG_INFO("Player[{}] instance created", pid);

        playerMap_.insert_or_assign(pid, shell);
        SPDLOG_INFO("Add player[{}] to PlayerManager", pid);

        lock.unlock();

        // Bind player instance to PlayerShell
        shell->initialPlayer(ch, pid, std::move(plr), data);
        shell->start();
        SPDLOG_INFO("Player[{}] instance started", pid);
    }

    void PlayerManager::removePlayer(const PlayerID &pid) {
        if (!getWorld()->isRunning())
            return;

        shared_ptr<PlayerShell> shell;

        {
            unique_lock lock{mtx_};

            if (const auto it = playerMap_.find(pid); it != playerMap_.end()) {
                shell = it->second;
                playerMap_.erase(it);
            }
        }

        if (shell != nullptr) {
            SPDLOG_INFO("Remove player[{}]", pid);
            shell->shutdown();
        }
    }

    shared_ptr<PlayerShell> PlayerManager::findPlayer(const PlayerID &pid) const {
        if (!getWorld()->isRunning())
            return nullptr;

        shared_lock lock{mtx_};
        const auto it = playerMap_.find(pid);
        if (it == playerMap_.end())
            return nullptr;

        if (auto res = it->second; res != nullptr && res->isRunning())
            return res;

        return nullptr;
    }

    PlayerManager::PlayerHandle PlayerManager::createPlayer(ActorContext *ctx) {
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
