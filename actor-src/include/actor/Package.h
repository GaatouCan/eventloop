#pragma once

#include "actor.export.h"

#include <common/BufferHeap.h>
#include <recycler/Recyclable.h>
#include <recycler/RecyclerHandle.h>
#include <network/Message.h>

#include <string>
#include <vector>

namespace uranus::actor {

    using network::Message;
    using recycler::Recyclable;
    using recycler::RecyclerHandle;

    class ACTOR_API Package final : public Message, public Recyclable {

        using ByteArray = std::vector<std::byte, BufferAllocator<std::byte>>;

        // DECLARE_RECYCLER_GET(Package)
    private:
        template<class T>
        friend struct uranus::recycler::RecyclerHandle;

        template<class T> requires std::derived_from<T, uranus::recycler::Recyclable>
        friend struct uranus::recycler::detail::ElementDeleter;

        template<class T> requires std::derived_from<T, uranus::recycler::Recyclable>
        friend class uranus::recycler::Recycler;

        friend class _PackagePool;
        using PackageRecyclerHandle = RecyclerHandle<Package>;

    public:
        using PackageUnique = std::unique_ptr<Package, uranus::recycler::detail::RecyclableDeleter<Package> >;
        using PackageShared = std::shared_ptr<Package>;

        static Package *Get();

        static PackageUnique GetUnique();

        static PackageUnique GetShared();

        static void ShrinkPool();

    private:

        explicit Package(PackageRecyclerHandle &&handle);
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
        void Initial() override;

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
