#pragma once

#include "actor/DataAsset.h"

#include <system_error>


namespace uranus::actor::async{

    using std::error_code;

    class ACTOR_API AsyncResult : public DataAsset {

    public:
        AsyncResult();
        ~AsyncResult() override;

        // 异步结果不应该克隆
        [[nodiscard]] DataAsset *clone() const final {
            return nullptr;
        }

    public:
        error_code code_;
    };
}
