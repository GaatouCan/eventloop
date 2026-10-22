#pragma once

#include "runtime.export.h"

#include <common/noncopy.h>
#include <memory>
#include <absl/functional/any_invocable.h>

namespace uranus::actor {
    class GameWorld;
}

namespace uranus::runtime {

    using actor::GameWorld;
    using absl::AnyInvocable;
    using std::unique_ptr;
    using std::make_unique;


    class RUNTIME_API ApplicationLauncher final {

        ApplicationLauncher();
        ~ApplicationLauncher();

    public:
        DISABLE_COPY_MOVE(ApplicationLauncher)

        static ApplicationLauncher *Instance();

        static void Run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb);

    private:
        void _Run(int argc, char **argv, AnyInvocable<void(GameWorld *)> &&cb) const;

    private:
        unique_ptr<GameWorld> world_;
    };
}
