#pragma once

#include <compare>
#include <cstdint>
#include <spdlog/fmt/fmt.h>

namespace uranus::actor::service {
    struct ServiceID {
        int32_t server_id = 0;
        int32_t unique_id = 0;

        constexpr ServiceID() = default;

        constexpr ServiceID(const int32_t server, const int32_t unique) noexcept
            : server_id(server),
              unique_id(unique) {
        }

        constexpr ServiceID(const int64_t sid) noexcept
            : server_id(static_cast<int32_t>(static_cast<uint64_t>(sid) >> 32)),
              unique_id(static_cast<int32_t>(sid)) {
        }

        constexpr operator int64_t() const noexcept {
            const uint64_t value = (static_cast<uint64_t>(static_cast<uint32_t>(server_id)) << 32) |
                static_cast<uint64_t>(static_cast<uint32_t>(unique_id));
            return static_cast<int64_t>(value);
        }

        constexpr bool operator==(const ServiceID &) const = default;

        constexpr auto operator<=>(const ServiceID &other) const noexcept {
            return static_cast<int64_t>(*this) <=> static_cast<int64_t>(other);
        }
    };

    static_assert(sizeof(ServiceID) == sizeof(int64_t));

    static constexpr auto kInvalidServiceID = ServiceID{-1, -1};
}

template <>
struct std::hash<uranus::actor::service::ServiceID> {
    size_t operator()(const uranus::actor::service::ServiceID &sid) const noexcept {
        return std::hash<int64_t>{}(sid);
    }
};

template <>
struct fmt::formatter<uranus::actor::service::ServiceID> : formatter<int64_t> {
    template <typename FormatContext>
    auto format(const uranus::actor::service::ServiceID& sid, FormatContext& ctx) const {
        return formatter<int64_t>::format(static_cast<int64_t>(sid), ctx);
    }
};
