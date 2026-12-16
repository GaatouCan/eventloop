#pragma once

#include <atomic>
#include <concepts>
#include <cstdint>
#include <limits>
#include <mutex>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <utility>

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
        void releaseID(T id);
        void discardID(T id);
        void recycleID(T id);

        [[nodiscard]] bool isInUsing(T id) const;

    protected:
        const T start_;
        std::atomic<T> next_;
        mutable std::mutex mtx_;
        std::set<T> discards_;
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
        if (const auto iter = recycled_.begin(); iter != recycled_.end()) {
            const auto res = *iter;
            recycled_.erase(iter);
            return res;
        }

        // 仅在需要新编号时持锁检查上限，避免递增回绕后重复使用旧标识。
        if (next_.load() == (std::numeric_limits<T>::max)()) {
            throw std::overflow_error("IdentFactory ID space exhausted");
        }

        return next_++;
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    void IdentFactory<T>::releaseID(T id) {
        std::unique_lock lock{mtx_};

        if (id < start_ || id >= next_.load() || discards_.contains(id))
            return;

        if (!recycled_.insert(id).second)
            return;

        const auto allocated = static_cast<std::uintmax_t>(next_.load()) - static_cast<std::uintmax_t>(start_);
        if (discards_.empty() && recycled_.size() == allocated) {
            recycled_.clear();
            next_ = start_;
        }
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    void IdentFactory<T>::discardID(T id) {
        std::unique_lock lock{mtx_};

        if (id < start_ || id >= next_.load() || recycled_.contains(id))
            return;

        discards_.insert(id);
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    void IdentFactory<T>::recycleID(T id) {
        std::unique_lock lock{mtx_};

        if (id < start_ || id >= next_.load())
            return;

        if (auto node = discards_.extract(id); !node.empty()) {
            if (!recycled_.insert(std::move(node)).inserted)
                return;

            const auto allocated = static_cast<std::uintmax_t>(next_.load()) - static_cast<std::uintmax_t>(start_);
            if (discards_.empty() && recycled_.size() == allocated) {
                recycled_.clear();
                next_ = start_;
            }
        }
    }

    template<class T>
    requires (std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>)
    bool IdentFactory<T>::isInUsing(T id) const {
        std::lock_guard lock{mtx_};
        return id >= start_ && id < next_.load() && !discards_.contains(id) && !recycled_.contains(id);
    }
}
