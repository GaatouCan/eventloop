#pragma once

#include "common.export.h"

#include <array>
#include <string>
#include <memory>
#include <chrono>
#include <filesystem>
#include <string_view>

namespace uranus::utils {

#if defined(_WIN32) || defined(_WIN64)
    constexpr auto kDynamicLibraryExtension = ".dll";
#elif defined(__APPLE__) || defined(__MACH__)
    constexpr auto kDynamicLibraryExtension = ".dylib";
#else
    constexpr auto kDynamicLibraryExtension = ".so";
#endif


    // Pure inline SHA-1 calculation function (no header-only class, no ODR risk)
    COMMON_API std::array<uint8_t, 20> SHA1Calculate(std::string_view sv);

    COMMON_API std::filesystem::path GetExecutableDirectory();

    COMMON_API std::string_view FileExtension(std::string_view path);

    COMMON_API std::string_view TrimDoubleQuotes(std::string_view sv);

    COMMON_API std::string_view TrimString(std::string_view sv);

    template<typename Func>
    requires std::invocable<Func, std::string_view>
    void SplitString(std::string_view sv, const char delim, const size_t max_parts, Func &&fn) {
        size_t count = 1;

        while (!sv.empty() && count < max_parts) {
            const size_t pos = sv.find(delim);
            if (pos == std::string_view::npos)
                break;

            if (auto token = TrimString(sv.substr(0, pos)); !token.empty())
                fn(token);

            sv.remove_prefix(pos + 1);
            ++count;
        }

        // The last part
        if (auto token = TrimString(sv); !token.empty())
            fn(token);
    }

    template<typename Func>
    requires std::invocable<Func, std::string_view>
    void SplitString(std::string_view sv, const char delim, Func &&fn) {
        SplitString(sv, delim, (std::numeric_limits<size_t>::max)(), std::forward<Func>(fn));
    }

    template<typename Func>
    requires std::invocable<Func, std::string_view, std::string_view>
    void DivideString(std::string_view sv, const char delim, Func &&fn) {
        if (const auto pos = sv.find(delim); pos != std::string_view::npos) {
            auto lhs = sv.substr(0, pos);
            auto rhs = sv.substr(pos + 1);
            fn(lhs, rhs);
        } else {
            fn(sv, std::string_view{});
        }
    }

    constexpr unsigned int StringToTag_Internal(const char *s, const size_t l, const unsigned int h) {
        // Unsets the 6 high bits of h, therefore no overflow happens
        return (l == 0) ? h : StringToTag_Internal(s + 1, l - 1,(((std::numeric_limits<unsigned int>::max)() >> 6) & h * 33) ^ static_cast<unsigned char>(*s));
    }

    inline unsigned int StringToTag(const std::string &str) {
        return StringToTag_Internal(str.data(), str.size(), 0);
    }

    inline unsigned int StringToTag(const std::string_view sv) {
        return StringToTag_Internal(sv.data(), sv.size(), 0);
    }

    namespace udl {
        constexpr unsigned int operator""_t(const char *s, const size_t l) {
            return StringToTag_Internal(s, l, 0);
        }
    }

    template<class Derived, class Base, class Deleter>
    std::unique_ptr<Derived, Deleter> UniqueCast(std::unique_ptr<Base, Deleter> &base) {
        static_assert(std::derived_from<Derived, Derived>, "bad down cast");

        if (base == nullptr)
            return nullptr;

        auto *raw = dynamic_cast<Derived *>(base.get());
        if (raw == nullptr)
            return nullptr;

        auto del = std::move(base.get_deleter());
        (void)base.release();

        return {raw, std::move(del)};
    }

    inline long long SystemTimePointToLonglong(const std::chrono::system_clock::time_point tp = std::chrono::system_clock::now()) {
        const auto duration = tp.time_since_epoch();
        return std::chrono::duration_cast<std::chrono::seconds>(duration).count();
    }

    inline std::chrono::system_clock::time_point LongLongToSystemTimePoint(const long long time) {
        return std::chrono::system_clock::time_point(std::chrono::seconds(time));
    }
}
