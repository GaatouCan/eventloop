#pragma once

#include <compare>
#include <cstdint>
#include <spdlog/fmt/fmt.h>

namespace uranus::actor::player {

    struct PlayerID {
        int32_t server_id = 0;
        int32_t unique_id = 0;

        constexpr PlayerID() = default;

        constexpr PlayerID(const int32_t server, const int32_t unique) noexcept
            : server_id(server),
              unique_id(unique) {
        }

        constexpr PlayerID(const int64_t sid) noexcept
            : server_id(static_cast<int32_t>(static_cast<uint64_t>(sid) >> 32)),
              unique_id(static_cast<int32_t>(sid)) {
        }

        constexpr operator int64_t() const noexcept {
            const uint64_t value = (static_cast<uint64_t>(static_cast<uint32_t>(server_id)) << 32) |
                static_cast<uint64_t>(static_cast<uint32_t>(unique_id));
            return static_cast<int64_t>(value);
        }

        constexpr bool operator==(const PlayerID &) const = default;

        constexpr auto operator<=>(const PlayerID &other) const noexcept {
            return static_cast<int64_t>(*this) <=> static_cast<int64_t>(other);
        }
    };

    static_assert(sizeof(PlayerID) == sizeof(int64_t));

    static constexpr auto kInvalidPlayerID = PlayerID{-1, -1};
}

template <>
struct std::hash<uranus::actor::player::PlayerID> {
    size_t operator()(const uranus::actor::player::PlayerID &sid) const noexcept {
        return std::hash<int64_t>{}(static_cast<int64_t>(sid));
    }
};

template <>
struct fmt::formatter<uranus::actor::player::PlayerID> : formatter<int64_t> {
    template <typename FormatContext>
    auto format(const uranus::actor::player::PlayerID& pid, FormatContext& ctx) const {
        return formatter<int64_t>::format(static_cast<int64_t>(pid), ctx);
    }
};