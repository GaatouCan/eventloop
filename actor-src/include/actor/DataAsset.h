#pragma once

#include "actor/actor.export.h"

namespace uranus::actor {

    /***************************************************************************
     * 玩家或服务初始化参数以及信封中业务数据的多态基类。
     * 初始化回调借用数据，信封中的数据由 unique_ptr 持有。
     **************************************************************************/
    class ACTOR_API DataAsset {

    public:
        DataAsset();
        virtual ~DataAsset();

        // 可复制的数据返回由调用方接管的独立副本。不支持复制的类型可返回 nullptr，例如 AsyncResult。
        [[nodiscard]] virtual DataAsset *clone() const = 0;
    };
}

#define ASSERT_DATAASSET_TYPE(type, ptr) \
    assert(dynamic_cast<type *>(ptr) != nullptr);
