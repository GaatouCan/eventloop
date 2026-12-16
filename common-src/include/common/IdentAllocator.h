#pragma once

#include <atomic>
#include <concepts>
#include <cstdint>
#include <limits>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <stdexcept>
#include <type_traits>
#include <utility>


namespace uranus::common {
    

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    class IdentAllocator {
        struct EmptyMutex {
        };

        using AllocatorMutex = std::conditional_t<bConcurrent, std::shared_mutex, EmptyMutex>;
        using IntegralType = std::conditional_t<bConcurrent, std::atomic<Type>, Type>;

    public:
        IdentAllocator();
        explicit IdentAllocator(Type start);

        Type acquireID();
        void releaseID(Type id);
        void discardID(Type id);
        void recycleID(Type id);

        Type usage() const;

        [[nodiscard]] bool isInUsing(Type id) const;

    private:
        const Type start_;

        std::set<Type> discards_;
        std::set<Type> recycled_;

        mutable AllocatorMutex mtx_;
        IntegralType next_;
    };

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    IdentAllocator<Type, bConcurrent>::IdentAllocator()
        : start_(0),
          next_(0) {
    }

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    IdentAllocator<Type, bConcurrent>::IdentAllocator(Type start)
        : start_(start),
          next_(start) {
        if constexpr (std::signed_integral<Type>) {
            if (start < 0) {
                throw std::runtime_error("IdentAllocator start must be non-negative");
            }
        }
    }

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    Type IdentAllocator<Type, bConcurrent>::acquireID() {
        if constexpr (bConcurrent) {
            std::unique_lock lock{mtx_};
            if (const auto iter = recycled_.begin(); iter != recycled_.end()) {
                const auto res = *iter;
                recycled_.erase(iter);
                return res;
            }

            // 回收池为空才检查上限；检查和递增共用此锁，失败时不增加使用计数。
            if (next_.load() == (std::numeric_limits<Type>::max)()) {
                throw std::overflow_error("IdentAllocator ID space exhausted");
            }

            return next_++;
        }
        else {
            if (const auto iter = recycled_.begin(); iter != recycled_.end()) {
                const auto res = *iter;
                recycled_.erase(iter);
                return res;
            }

            if (next_ == (std::numeric_limits<Type>::max)()) {
                throw std::overflow_error("IdentAllocator ID space exhausted");
            }
            return next_++;
        }
    }

    template<class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    void IdentAllocator<Type, bConcurrent>::releaseID(Type id) {
        if constexpr (bConcurrent) {
            std::unique_lock lock{mtx_};

            // 只接受已分配区间 [start_, next_id_) 内的 id,否则会破坏"全部回收"的判定
            if (id < start_ || id >= next_.load() || discards_.contains(id))
                return;

            if (!recycled_.insert(id).second)
                return;

            const auto allocated = static_cast<std::uintmax_t>(next_.load()) - static_cast<std::uintmax_t>(start_);
            if (discards_.empty() && recycled_.size() == allocated) {
                recycled_.clear();
                next_ = start_;
            }
        } else {
            if (id < start_ || id >= next_ || discards_.contains(id))
                return;

            if (!recycled_.insert(id).second)
                return;

            const auto allocated = static_cast<std::uintmax_t>(next_) - static_cast<std::uintmax_t>(start_);
            if (discards_.empty() && recycled_.size() == allocated) {
                recycled_.clear();
                next_ = start_;
            }
        }
    }

    template<class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    void IdentAllocator<Type, bConcurrent>::discardID(Type id) {
        if constexpr (bConcurrent) {
            std::unique_lock lock{mtx_};

            if (id < start_ || id >= next_.load() || recycled_.contains(id))
                return;

            discards_.insert(id);
        } else {
            if (id < start_ || id >= next_ || recycled_.contains(id))
                return;

            discards_.insert(id);
        }
    }

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    void IdentAllocator<Type, bConcurrent>::recycleID(Type id) {
        if constexpr (bConcurrent) {
            std::unique_lock lock{mtx_};

            // 只接受已分配区间 [start_, next_id_) 内的 id,否则会破坏"全部回收"的判定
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
        else {
            if (id < start_ || id >= next_)
                return;

            if (auto node = discards_.extract(id); !node.empty()) {
                if (!recycled_.insert(std::move(node)).inserted)
                    return;

                const auto allocated = static_cast<std::uintmax_t>(next_) - static_cast<std::uintmax_t>(start_);
                if (discards_.empty() && recycled_.size() == allocated) {
                    recycled_.clear();
                    next_ = start_;
                }
            }
        }
    }


    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    Type IdentAllocator<Type, bConcurrent>::usage() const {
        if constexpr (bConcurrent) {
            std::shared_lock lock{mtx_};
            return static_cast<Type>(next_.load() - start_ - discards_.size() - recycled_.size());
        }
        return static_cast<Type>(next_ - start_ - discards_.size() - recycled_.size());
    }

    template<class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    bool IdentAllocator<Type, bConcurrent>::isInUsing(Type id) const {
        if constexpr (bConcurrent) {
            std::shared_lock lock{mtx_};
            return id >= start_ && id < next_.load() && !discards_.contains(id) && !recycled_.contains(id);
        } else {
            return id >= start_ && id < next_ && !discards_.contains(id) && !recycled_.contains(id);
        }
    }
}
