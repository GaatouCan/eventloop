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
        IdentFactory();
        virtual ~IdentFactory() = default;

        IdentFactory(IdentFactory const &) = delete;
        IdentFactory &operator=(IdentFactory const &) = delete;

        IdentFactory(IdentFactory &&) noexcept = delete;
        IdentFactory &operator=(IdentFactory &&) noexcept = delete;

        explicit IdentFactory(T start);

        T AcquireID();
        void RecycleID(T id);

    protected:
        const T start_;
        std::atomic<T> next_id_;
        std::mutex mtx_;
        std::set<T> recycled_;
    };

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    IdentFactory<T>::IdentFactory()
        : start_(0),
          next_id_(0) {
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    IdentFactory<T>::IdentFactory(T start)
        : start_(start),
          next_id_(start) {
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    T IdentFactory<T>::AcquireID() {
        std::unique_lock lock{mtx_};
        if (!recycled_.empty()) {
            auto it = recycled_.begin();
            auto result = *it;
            recycled_.erase(it);

            return result;
        }

        return next_id_.fetch_add(1);
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    void IdentFactory<T>::RecycleID(T id) {
        std::unique_lock lock{mtx_};

        if (id < start_ || id >= next_id_.load())
            return;

        if (!recycled_.insert(id).second)
            return;

        if (recycled_.size() == static_cast<std::size_t>(next_id_.load() - start_)) {
            recycled_.clear();
            next_id_ = start_;
        }
    }
}
