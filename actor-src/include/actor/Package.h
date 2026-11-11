#pragma once

#include "actor.export.h"

#include <common/BufferHeap.h>
#include <network/Message.h>
#include <common/Recyclable.h>
#include <common/RecyclerHandle.h>

#include <string>
#include <vector>

namespace uranus::actor {

    using network::Message;
    using common::BufferAllocator;
    using common::Recyclable;
    using common::RecyclerHandle;

    class ACTOR_API Package final : public Message, public Recyclable {

        using ByteArray = std::vector<std::byte, BufferAllocator<std::byte>>;

        DECLARE_RECYCLER_GET(Package)

        explicit Package(PackageRecyclerHandle &&handle);
        ~Package() override;

    public:

        Package() = delete;

        Package &operator=(const Package &rhs);
        Package &operator=(Package &&rhs) noexcept;

        void setID(int64_t id);
        [[nodiscard]] int64_t getID() const;

        void setPayload(const std::string& data);
        void setPayload(const std::vector<std::byte>& bytes);
        void setPayload(const uint8_t* data, size_t length);

        [[nodiscard]] std::string toString() const;

        void recycle() override;

        void copyFrom(const Message *) override;
        void takeFrom(Message *) noexcept override;

    protected:
        void initial() override;

    private:
        PackageRecyclerHandle handle_;

    public:
        int64_t id_;
        ByteArray payload_;
    };
}

template <>
struct uranus::network::MessageTraits<uranus::actor::Package>
{
    using Wrapper = actor::Package::PackageUnique;
};
