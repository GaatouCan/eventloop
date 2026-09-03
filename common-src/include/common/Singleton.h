#pragma once

#include <mutex>


namespace uranus {

    template<class T>
    class Singleton {

    protected:
        Singleton() = default;
        virtual ~Singleton() = default;

    public:
        Singleton(Singleton const &) = delete;
        Singleton &operator=(Singleton const &) = delete;

        Singleton(Singleton &&) noexcept = delete;
        Singleton &operator=(Singleton &&) noexcept = delete;

        /**
         * 获取单例实列引用
         * @return
         */
        static T &Instance() {
            static T _inst;
            static std::once_flag once;

            std::call_once(once, [&] {
                if (!_inst.IsInitial()) {
                    _inst.Initial();
                }
            });

            return _inst;
        }

    protected:
        [[nodiscard]] virtual bool IsInitial() const noexcept {
            return true;
        }

        virtual void Initial() {}
    };
}
