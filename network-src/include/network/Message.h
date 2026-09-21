#pragma once

#include "network.export.h"

#include <memory>

namespace uranus::network {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class NETWORK_API Message {

    public:
        Message();
        virtual ~Message();

        virtual void CopyFrom(const Message *) = 0;
        virtual void TakeFrom(Message *) noexcept = 0;

        void CopyTo(Message *) const;
        void MoveTo(Message *);
    };

    template<class T>
    concept MessageType = std::derived_from<kClearType<T>, Message>;

    template<MessageType T>
    struct MessageTraits {
        using Wrapper = std::unique_ptr<T>;
    };
}
