#pragma once

#include <atomic>
#include <concepts>
#include <limits>
#include <mutex>
#include <set>
#include <stdexcept>

namespace uranus::common {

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

        T acquireID();
        void recycleID(T id);

    protected:
        const T start_;
        std::atomic<T> next_;
        std::mutex mtx_;
        std::set<T> recycled_;
    };

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    IdentFactory<T>::IdentFactory()
        : start_(0),
          next_(0) {
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    IdentFactory<T>::IdentFactory(T start)
        : start_(start),
          next_(start) {
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    T IdentFactory<T>::acquireID() {
        std::unique_lock lock{mtx_};
        if (!recycled_.empty()) {
            auto it = recycled_.begin();
            auto result = *it;
            recycled_.erase(it);

            return result;
        }

        // 仅在需要新编号时持锁检查上限，避免递增回绕后重复使用旧标识。
        if (next_.load() == (std::numeric_limits<T>::max)()) {
            throw std::overflow_error("IdentFactory ID space exhausted");
        }
        return next_.fetch_add(1);
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    void IdentFactory<T>::recycleID(T id) {
        std::unique_lock lock{mtx_};

        if (id < start_ || id >= next_.load())
            return;

        if (!recycled_.insert(id).second)
            return;

        if (recycled_.size() == static_cast<std::size_t>(next_.load() - start_)) {
            recycled_.clear();
            next_ = start_;
        }
    }
}
