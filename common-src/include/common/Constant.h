#pragma once

#include <string>

namespace uranus {

    template<class T>
    class Constant {

    public:
        Constant() = default;
        virtual ~Constant() = default;

        [[nodiscard]] virtual int GetID() const = 0;
        [[nodiscard]] virtual std::string GetName() const = 0;
    };
}
