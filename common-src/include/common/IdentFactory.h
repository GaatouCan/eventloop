#pragma once

#include <atomic>
#include <concepts>
#include <mutex>
#include <set>

namespace uranus {

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    class IdentFactory {

    public:
        IdentFactory() = default;
        virtual ~IdentFactory() = default;

        IdentFactory(IdentFactory const &) = delete;
        IdentFactory &operator=(IdentFactory const &) = delete;

        IdentFactory(IdentFactory &&) noexcept = delete;
        IdentFactory &operator=(IdentFactory &&) noexcept = delete;

        explicit IdentFactory(T start);

        T AcquireID();
        void RecycleID(T id);

    protected:
        std::atomic<T> next_id_;
        std::mutex mtx_;
        std::set<T> recycled_;
    };

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    IdentFactory<T>::IdentFactory(T start)
        : next_id_(start) {
    }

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
