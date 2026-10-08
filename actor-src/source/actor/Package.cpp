#include "actor/Package.h"

namespace uranus::actor {

    IMPLEMENT_RECYCLER_GET(Package)

    Package::Package(const PackageRecyclerHandle &handle)
        : handle_(handle),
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

    void Package::SetID(const int64_t id) {
        id_ = id;
    }

    int64_t Package::GetID() const {
        return id_;
    }

    void Package::SetPayload(const std::string &data) {
        payload_.clear();
        payload_.resize(data.size());
        std::memcpy(payload_.data(), data.data(), data.size());
    }

    void Package::SetPayload(const std::vector<std::byte> &bytes) {
        payload_.clear();
        payload_.resize(bytes.size());
        std::memcpy(payload_.data(), bytes.data(), bytes.size());
    }

    void Package::SetPayload(const uint8_t *data, const size_t length) {
        payload_.clear();
        payload_.resize(length);
        std::memcpy(payload_.data(), data, length);
    }

    std::string Package::ToString() const {
        return { reinterpret_cast<const char*>(payload_.data()), payload_.size() };
    }

    void Package::OnAcquire() {
        handle_.OnAcquire();
    }

    void Package::Recycle() {
        id_ = -1;
        payload_.clear();
        handle_.OnRecycle(this);
    }

    void Package::CopyFrom(const Message *other) {
        auto *rhs = dynamic_cast<const Package *>(other);
        *this = *rhs;
    }

    void Package::TakeFrom(Message *other) noexcept {
        auto *rhs = dynamic_cast<Package *>(other);
        *this = std::move(*rhs);
    }

    IMPLEMENT_RECYCLER(Package)
}
