#pragma once

#include <set>
#include <atomic>
#include <mutex>
#include <concepts>


namespace uranus {
    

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

        Type AcquireID();
        void RecycleID(Type id);

        Type GetUsage() const;

    private:
        std::set<Type> recycled_;
        AllocatorMutex mtx_;
        IntegralType next_id_;
        IntegralType usage_;
    };

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    IdentAllocator<Type, bConcurrent>::IdentAllocator()
        : next_id_(0),
          usage_(0) {
    }

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    IdentAllocator<Type, bConcurrent>::IdentAllocator(Type start)
        : next_id_(start),
          usage_(0) {
    }

    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    Type IdentAllocator<Type, bConcurrent>::AcquireID() {
        if constexpr (bConcurrent) {
            std::unique_lock lock(mtx_);
            if (const auto iter = recycled_.begin(); iter != recycled_.end()) {
                const auto res = *iter;
                recycled_.erase(iter);
                ++usage_;
                return res;
            }
        }
        else {
            if (const auto iter = recycled_.begin(); iter != recycled_.end()) {
                const auto res = *iter;
                recycled_.erase(iter);
                ++usage_;
                return res;
            }
        }

        ++usage_;
        return next_id_++;
    }


    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    void IdentAllocator<Type, bConcurrent>::RecycleID(Type id) {
        bool result = false;
        if constexpr (bConcurrent) {
            std::unique_lock lock(mtx_);
            const auto [it, ret] = recycled_.emplace(id);
            result = ret;
        }
        else {
            const auto [it, ret] = recycled_.emplace(id);
            result = ret;
        }

        if (result)
            --usage_;

        if constexpr (bConcurrent) {
            usage_ = usage_.load() > 0 ? usage_.load() : 0;
        }
        else {
            usage_ = usage_ > 0 ? usage_ : 0;
        }
    }


    template <class Type, bool bConcurrent>
    requires (std::integral<Type> && !std::same_as<std::remove_cv_t<Type>, bool>)
    Type IdentAllocator<Type, bConcurrent>::GetUsage() const {
        if constexpr (bConcurrent) {
            return usage_.load();
        }
        return usage_;
    }
}
