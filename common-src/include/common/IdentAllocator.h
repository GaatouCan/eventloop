#pragma once

#include <set>
#include <atomic>
#include <mutex>
#include <concepts>
#include <limits>
#include <stdexcept>


namespace uranus::common {
    

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    class IdentAllocator {
        struct EmptyMutex {
        };

        using AllocatorMutex = std::conditional_t<bConcurrent, std::mutex, EmptyMutex>;
        using IntegralType = std::conditional_t<bConcurrent, std::atomic<Type>, Type>;

    public:
        IdentAllocator();
        explicit IdentAllocator(Type start);

        Type acquireID();
        void recycleID(Type id);

        Type usage() const;

    private:
        const Type start_;
        std::set<Type> recycled_;
        AllocatorMutex mtx_;
        IntegralType next_;
        IntegralType usage_;
    };

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    IdentAllocator<Type, bConcurrent>::IdentAllocator()
        : start_(0),
          next_(0),
          usage_(0) {
    }

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    IdentAllocator<Type, bConcurrent>::IdentAllocator(Type start)
        : start_(start),
          next_(start),
          usage_(0) {
    }

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    Type IdentAllocator<Type, bConcurrent>::acquireID() {
        if constexpr (bConcurrent) {
            std::unique_lock lock{mtx_};
            if (const auto iter = recycled_.begin(); iter != recycled_.end()) {
                const auto res = *iter;
                recycled_.erase(iter);
                ++usage_;
                return res;
            }

            // 回收池为空才检查上限；检查和递增共用此锁，失败时不增加使用计数。
            if (next_.load() == (std::numeric_limits<Type>::max)()) {
                throw std::overflow_error("IdentAllocator ID space exhausted");
            }
            ++usage_;
            return next_++;
        }
        else {
            if (const auto iter = recycled_.begin(); iter != recycled_.end()) {
                const auto res = *iter;
                recycled_.erase(iter);
                ++usage_;
                return res;
            }

            if (next_ == (std::numeric_limits<Type>::max)()) {
                throw std::overflow_error("IdentAllocator ID space exhausted");
            }
            ++usage_;
            return next_++;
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

            // 重复回收直接忽略
            if (!recycled_.emplace(id).second)
                return;

            --usage_;

            // 所有分配出去的 id 都已回收:清空回收池,next_id_ 回到初始值
            if (recycled_.size() == static_cast<std::size_t>(next_.load() - start_)) {
                recycled_.clear();
                next_ = start_;
                usage_ = 0;
            }
        }
        else {
            if (id < start_ || id >= next_)
                return;

            if (!recycled_.emplace(id).second)
                return;

            --usage_;

            if (recycled_.size() == static_cast<std::size_t>(next_ - start_)) {
                recycled_.clear();
                next_ = start_;
                usage_ = 0;
            }
        }
    }


    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    Type IdentAllocator<Type, bConcurrent>::usage() const {
        if constexpr (bConcurrent) {
            return usage_.load();
        }
        return usage_;
    }
}
