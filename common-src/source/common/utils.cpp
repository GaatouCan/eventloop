#include "common/utils.h"
#include <bit>
#include <random>
#include <system_error>


#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#elif defined(__APPLE__) || defined(__MACH__)
#include <mach-o/dyld.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

namespace uranus::common::utils {
    std::array<uint8_t, 20> sha1Calculate(const std::string_view sv) {
        // Initial hash values
        uint32_t h0 = 0x67452301u;
        uint32_t h1 = 0xEFCDAB89u;
        uint32_t h2 = 0x98BADCFEu;
        uint32_t h3 = 0x10325476u;
        uint32_t h4 = 0xC3D2E1F0u;

        auto transform = [&](const uint8_t block[64]) {
            uint32_t w[80];

            for (int i = 0; i < 16; ++i) {
                w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
                       (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
                       (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
                       (static_cast<uint32_t>(block[i * 4 + 3]));
            }

            for (int i = 16; i < 80; ++i) {
                w[i] = std::rotl(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
            }

            uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
            for (int i = 0; i < 80; ++i) {
                uint32_t f, k;

                if (i < 20) {
                    f = (b & c) | ((~b) & d);
                    k = 0x5A827999u;
                } else if (i < 40) {
                    f = b ^ c ^ d;
                    k = 0x6ED9EBA1u;
                } else if (i < 60) {
                    f = (b & c) | (b & d) | (c & d);
                    k = 0x8F1BBCDCu;
                } else {
                    f = b ^ c ^ d;
                    k = 0xCA62C1D6u;
                }

                const uint32_t temp = std::rotl(a, 5) + f + e + k + w[i];

                e = d;
                d = c;
                c = std::rotl(b, 30);
                b = a;
                a = temp;
            }

            h0 += a;
            h1 += b;
            h2 += c;
            h3 += d;
            h4 += e;
        };

        // Process full 64-byte blocks directly from input
        const auto *data = reinterpret_cast<const uint8_t *>(sv.data());
        size_t len = sv.size();
        const uint64_t bit_len = len * 8ull;

        while (len >= 64) {
            transform(data);
            data += 64;
            len -= 64;
        }

        // Pad the final block(s)
        uint8_t buffer[64] = {0};
        size_t idx = 0;
        // Copy remaining bytes
        for (idx = 0; idx < len; ++idx) buffer[idx] = data[idx];
        // Append 0x80
        buffer[idx++] = 0x80;
        if (idx > 56) {
            // Not enough room for length, process this block and clear next
            for (size_t i = idx; i < 64; ++i) buffer[i] = 0;
            transform(buffer);
            // Prepare a new zeroed block
            for (size_t i = 0; i < 56; ++i) buffer[i] = 0;
            idx = 56;
        } else {
            // Pad zeros until 56
            for (size_t i = idx; i < 56; ++i) buffer[i] = 0;
            idx = 56;
        }
        // Append big-endian 64-bit message length
        for (int i = 7; i >= 0; --i) {
            buffer[idx++] = static_cast<uint8_t>((bit_len >> (i * 8)) & 0xFF);
        }

        transform(buffer);

        // Produce digest in big-endian
        auto store_be32 = [](uint32_t v, uint8_t *p) {
            p[0] = static_cast<uint8_t>((v >> 24) & 0xFF);
            p[1] = static_cast<uint8_t>((v >> 16) & 0xFF);
            p[2] = static_cast<uint8_t>((v >> 8) & 0xFF);
            p[3] = static_cast<uint8_t>(v & 0xFF);
        };

        std::array<uint8_t, 20> out{};

        store_be32(h0, out.data() + 0);
        store_be32(h1, out.data() + 4);
        store_be32(h2, out.data() + 8);
        store_be32(h3, out.data() + 12);
        store_be32(h4, out.data() + 16);

        return out;
    }

    std::filesystem::path getExecutableDirectory() {
#if defined(_WIN32) || defined(_WIN64)
        char buf[MAX_PATH];
        GetModuleFileName(nullptr, buf, MAX_PATH);
        return std::filesystem::path(buf).parent_path();
#elif defined(__APPLE__) || defined(__MACH__)
        uint32_t size = 0;
        _NSGetExecutablePath(nullptr, &size);
        if (size == 0)
            return {};

        std::string buffer(size, '\0');
        if (_NSGetExecutablePath(buffer.data(), &size) != 0)
            return {};

        const std::filesystem::path path(buffer.c_str());
        std::error_code ec;
        const auto resolved = std::filesystem::canonical(path, ec);
        return (ec ? path : resolved).parent_path();
#elif defined(__linux__)
        char buffer[1024];
        ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer));
        return std::filesystem::path(std::string(buffer, (len > 0) ? len : 0)).parent_path();
#endif
    }

    std::string_view fileExtension(const std::string_view path) {
        const auto pos = path.rfind('.');
        if (pos == std::string_view::npos || pos + 1 == path.size())
            return {};
        return path.substr(pos + 1);
    }

    std::string_view trimDoubleQuotes(const std::string_view sv) {
        if (sv.length() >= 2 && sv.front() == '"' && sv.back() == '"') {
            return sv.substr(1, sv.size() - 2);
        }
        return {sv.data(), sv.size()};
    }

    std::string_view trimString(const std::string_view sv) {
        auto is_space = [](const unsigned char c) { return std::isspace(c); };

        size_t start = 0;
        size_t end = sv.size();

        while (start < end && is_space(static_cast<unsigned char>(sv[start])))
            ++start;

        while (end > start && is_space(static_cast<unsigned char>(sv[end - 1])))
            --end;

        return sv.substr(start, end - start);
    }
}
