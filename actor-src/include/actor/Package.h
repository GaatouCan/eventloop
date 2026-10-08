#pragma once

#include "actor.export.h"

#include <common/BufferHeap.h>
#include <common/Recycler.h>
#include <network/Message.h>


namespace uranus::actor {

    using network::Message;

    class ACTOR_API Package final : public Message, public Recyclable {

        using ByteArray = std::vector<std::byte, BufferAllocator<std::byte>>;

        DECLARE_RECYCLER_GET(Package)

        explicit Package(const PackageRecyclerHandle &handle);
        ~Package() override;

    public:
        Package() = delete;

        Package &operator=(const Package &rhs);
        Package &operator=(Package &&rhs) noexcept;

        void SetID(int64_t id);
        [[nodiscard]] int64_t GetID() const;

        void SetPayload(const std::string& data);
        void SetPayload(const std::vector<std::byte>& bytes);
        void SetPayload(const uint8_t* data, size_t length);

        [[nodiscard]] std::string ToString() const;

        void Recycle() override;

        void CopyFrom(const Message *) override;
        void TakeFrom(Message *) noexcept override;

    protected:
        void OnAcquire() override;

    private:
        PackageRecyclerHandle handle_;

    public:
        int64_t id_;
        ByteArray payload_;
    };

    DECLARE_RECYCLER(Package)
}

template <>
struct uranus::network::MessageTraits<uranus::actor::Package>
{
    using Wrapper = actor::Package::PackageUnique;
};
