#pragma once

#include "common/Constant.h"

#include <atomic>
#include <absl/container/flat_hash_map.h>

namespace uranus {

    template<typename T>
    requires std::derived_from<T, Constant<T>>
    class ConstantPool {

    public:

    protected:
        virtual T CreateConstant(int id, const std::string &name) = 0;

    private:
        absl::flat_hash_map<std::string, T> constants_;
        std::atomic<int> next_id_;
    };
}
