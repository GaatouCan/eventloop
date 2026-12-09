#include "actor/Package.h"

#include <common/Recycler.h>

namespace uranus::actor {

    IMPLEMENT_RECYCLER_GET(Package)

    Package::Package(PackageRecyclerHandle &&handle)
        : handle_(std::move(handle)),
          id_(-1) {
    }

    Package::~Package() = default;

    Package &Package::operator=(const Package &rhs) {
        if (this != &rhs) {
            id_ = rhs.id_;
            payload_ = rhs.payload_;
        }

        return *this;
    }

    Package &Package::operator=(Package &&rhs) noexcept {
        if (this != &rhs) {
            id_ = rhs.id_;
            rhs.id_ = -1;

            payload_.clear();
            payload_.swap(rhs.payload_);
        }

        return *this;
    }

    void Package::setID(const int64_t id) noexcept {
        id_ = id;
    }

    int64_t Package::getID() const noexcept {
        return id_;
    }

    void Package::setPayload(const std::string &data) {
        payload_.clear();
        payload_.resize(data.size());
        std::memcpy(payload_.data(), data.data(), data.size());
    }

    void Package::setPayload(const std::vector<std::byte> &bytes) {
        payload_.clear();
        payload_.resize(bytes.size());
        std::memcpy(payload_.data(), bytes.data(), bytes.size());
    }

    void Package::setPayload(const uint8_t *data, const size_t length) {
        payload_.clear();
        payload_.resize(length);
        std::memcpy(payload_.data(), data, length);
    }

    std::string Package::toString() const {
        return { reinterpret_cast<const char*>(payload_.data()), payload_.size() };
    }

    void Package::initial() {
        handle_.initial();
    }

    void Package::recycle() {
        id_ = -1;
        payload_.clear();
        handle_.recycle(this);
    }

    void Package::copyFrom(const Message *other) {
        auto *rhs = dynamic_cast<const Package *>(other);
        *this = *rhs;
    }

    void Package::takeFrom(Message *other) noexcept {
        auto *rhs = dynamic_cast<Package *>(other);
        *this = std::move(*rhs);
    }
}
