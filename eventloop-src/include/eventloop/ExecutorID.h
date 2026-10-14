#pragma once

#include <compare>
#include <cstdint>

#ifdef __APPLE__
#include <absl/container/flat_hash_map.h>
#endif


namespace uranus::eventloop {

    struct ExecutorID final {

        constexpr ExecutorID() = default;

        constexpr ExecutorID(const int32_t scheduler_id, const int32_t index)
            : loop(scheduler_id),
              index(index) {
        }

        constexpr ExecutorID(int64_t id)
            : loop(static_cast<int32_t>(static_cast<uint64_t>(id) >> 32)),
              index(static_cast<int32_t>(id)) {

        }

        constexpr operator int64_t() const {
            const uint64_t value = (static_cast<uint64_t>(static_cast<uint32_t>(loop)) << 32) |
                static_cast<uint64_t>(static_cast<uint32_t>(index));
            return static_cast<int64_t>(value);
        }

        constexpr bool operator==(const ExecutorID &) const = default;

        constexpr auto operator<=>(const ExecutorID &other) const {
            return static_cast<int64_t>(*this) <=> static_cast<int64_t>(other);
        }

        int32_t loop = 0;
        int32_t index = 0;
    };

    static_assert(sizeof(ExecutorID) == sizeof(int64_t));

    static constexpr auto kInvalidExecutorID = ExecutorID{ -1, -1 };

    using TimerID = int64_t;
}

template <>
struct std::hash<uranus::eventloop::ExecutorID> {
    size_t operator()(const uranus::eventloop::ExecutorID &id) const noexcept {
        return std::hash<int64_t>{}(static_cast<int64_t>(id));
    }
};