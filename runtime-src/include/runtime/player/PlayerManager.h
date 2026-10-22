#pragma once

#include "runtime.export.h"

#include <actor/ServerModule.h>
#include <actor/player/PlayerShell.h>

#include <shared_mutex>
#include <absl/container/flat_hash_map.h>
#include <absl/functional/any_invocable.h>
#include <common/SharedLibrary.h>

namespace uranus::runtime {

    using std::shared_mutex;
    using std::unique_lock;
    using std::lock_guard;
    using std::shared_lock;
    using std::shared_ptr;
    using std::make_shared;
    using absl::AnyInvocable;
    using absl::flat_hash_map;
    using actor::GameWorld;
    using actor::ServerModule;
    using actor::ActorContext;
    using actor::BasePlayer;
    using actor::PlayerShell;
    using actor::PlayerChannel;
    using actor::PlayerID;
    using actor::DataAsset;


    class RUNTIME_API PlayerManager final : public ServerModule {

        using PlayerCreator = AnyInvocable<BasePlayer *(ActorContext *)>;
        using PlayerDeleter = AnyInvocable<void(BasePlayer *)>;
        using CreatorPointer = BasePlayer *(*)(ActorContext *);
        using DeleterPointer = void(*)(BasePlayer *);
        using PlayerHandle = PlayerShell::ActorHandle;

    public:
        explicit PlayerManager(GameWorld *world);
        ~PlayerManager() override;

        GAMEWORLD_MODULE(PlayerManager)

        void RegisterPlayer(PlayerCreator &&ctor);

        template<class T>
        requires std::derived_from<T, BasePlayer>
        void RegisterPlayerT();

        void OnStart() override;
        void OnTerminate() override;

        bool TryRebindChannel(const PlayerID &pid, const shared_ptr<PlayerChannel> &ch) const;

        void EmplacePlayer(const shared_ptr<PlayerChannel> &ch, DataAsset *data);
        void RemovePlayer(const PlayerID &pid);

        [[nodiscard]] shared_ptr<PlayerShell> Find(const PlayerID &pid) const;

    private:
        PlayerHandle CreatePlayer(ActorContext *ctx);

    private:
        SharedLibrary lib_;
        PlayerCreator creator_;
        PlayerDeleter deleter_;

        mutable shared_mutex mtx_;
        flat_hash_map<PlayerID, shared_ptr<PlayerShell>> plrs_;
    };

    template<class T>
    requires std::derived_from<T, BasePlayer>
    void PlayerManager::RegisterPlayerT() {
        this->RegisterPlayer([](ActorContext *ctx) {
            return new T(ctx);
        });
    }
}
