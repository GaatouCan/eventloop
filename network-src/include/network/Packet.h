#pragma once

#include "network.export.h"

#include <memory>

namespace uranus::network {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class NETWORK_API Packet {

    public:
        Packet();
        virtual ~Packet();

        virtual void CopyFrom(const Packet *) = 0;
        virtual void TakeFrom(Packet *) noexcept = 0;

        void CopyTo(Packet *) const;
        void MoveTo(Packet *);
    };

    template<class T>
    concept PacketType = std::derived_from<kClearType<T>, Packet>;

    template<PacketType T>
    struct PacketTraits {
        using Wrapper = std::unique_ptr<T>;
    };
}
