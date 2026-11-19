#pragma once

#include "network/network.export.h"

#include <memory>


namespace uranus::network {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class NETWORK_API Message {

    public:
        Message();
        virtual ~Message();

        virtual void copyFrom(const Message *) = 0;
        virtual void takeFrom(Message *) noexcept = 0;

        void copyTo(Message *) const;
        void moveTo(Message *);
    };

    template<class T>
    concept MessageType = std::derived_from<kClearType<T>, Message>;

    template<MessageType T>
    struct MessageTraits {
        using Wrapper = std::unique_ptr<T>;
    };
}
