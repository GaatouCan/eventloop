#pragma once

#include "Singleton.h"

#include <set>
#include <atomic>
#include <concepts>

namespace uranus {

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    class IdentFactory : public Singleton<IdentFactory<T>> {

        friend class Singleton<IdentFactory>;

    protected:
        IdentFactory() = default;
        ~IdentFactory() override = default;

    public:
        T AcquireID();
        void RecycleID(T id);

    protected:
        std::atomic<T> next_id_;
        std::mutex mtx_;
        std::set<T> recycled_;
    };

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    T IdentFactory<T>::AcquireID() {
        {
            std::unique_lock lock(mtx_);
            if (!recycled_.empty()) {
                auto it = recycled_.begin();
                auto result = *it;
                recycled_.erase(it);

                return result;
            }
        }

        auto id = next_id_.fetch_add(1);
        return id;
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    void IdentFactory<T>::RecycleID(T id) {
        if (id >= next_id_.load(std::memory_order_relaxed)) {
            return;
        }

        std::unique_lock lock(mtx_);
        recycled_.insert(id);
    }
}
