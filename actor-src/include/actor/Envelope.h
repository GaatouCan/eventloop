#pragma once

#include "Package.h"

#include <functional>
#include <variant>

namespace uranus::actor {
    using std::move_only_function;
    using PackageUnique = Package::PackageUnique;
    // using DataAssetHandle   = std::unique_ptr<DataAsset>;
    using ActorTask = move_only_function<void(class BaseActor *)>;

    enum class EnvelopeType : uint8_t {
        kInvalid    = 0,
        kPackage    = 1,
        kRequest    = 2,
        kResponse   = 3,
        kEvent      = 4,
        kTickInfo   = 5,
        kTask       = 6
    };


    struct ACTOR_API Envelope final {

        using Payload = std::variant<PackageUnique, ActorTask>;

        EnvelopeType type = EnvelopeType::kInvalid;
        int32_t flag = 0;

        int64_t source = 0;
        int64_t extend = 0;

        Payload payload;

        static Envelope FromPackage(
            int32_t flag,
            int64_t src,
            PackageUnique &&pkg
        );

        // static Envelope MakeRequest(
        //     int32_t flag,
        //     int64_t src,
        //     int64_t sess,
        //     PackageUnique &&req
        // );
        //
        // static Envelope MakeResponse(
        //     int32_t flag,
        //     int64_t src,
        //     int64_t sess,
        //     PackageUnique &&res
        // );
        //
        // static Envelope MakeEventData(
        //     int64_t evt,
        //     DataAssetHandle &&param
        // );

        static Envelope FromActorTask(ActorTask &&task);
    };
}
