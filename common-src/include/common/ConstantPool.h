#pragma once

#include "common/Constant.h"

#include <atomic>
#include <absl/container/flat_hash_map.h>

namespace uranus {

    template<typename T>
    requires std::derived_from<T, Constant<T>>
    class ConstantPool {

    public:

    private:
        T GetOrCreate(const std::string &name);

    protected:
        virtual T CreateConstant(int id, const std::string &name) = 0;

    private:
        absl::flat_hash_map<std::string, T> constants_;
        std::atomic<int> next_id_;
    };

    template<typename T>
    requires std::derived_from<T, Constant<T>>
    T ConstantPool<T>::GetOrCreate(const std::string &name) {
        const auto it = constants_.find(name);
        if (it != constants_.emplace()) {
            return it->second;
        }

        const T constant = this->CreateConstant(next_id_++, name);
        constants_[name] = constant;

        return constant;
    }
}
