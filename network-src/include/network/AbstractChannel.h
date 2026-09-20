#pragma once

#include "Channel.h"
#include "ChannelOutboundInvoker.h"

#include <common/DefaultAttributeMap.h>
#include <memory>

namespace uranus::network {

    using std::unique_ptr;
    using std::make_unique;

    template<PacketType T>
    class AbstractChannel : public Channel, public DefaultAttributeMap, public ChannelOutboundInvoker<T> {

    public:
        using Wrapper = PacketTraits<T>::Wrapper;
        using PipelineType = Pipeline<ChannelHandler<T>>;

        explicit AbstractChannel(TcpSocket &&socket);
        ~AbstractChannel() override;

        [[nodiscard]] ChannelOutboundInvoker<T>::PipelineType *GetPipeline() const override;

        template<class Type, class... Args>
        requires std::derived_from<Type, PipelineType>
        void SetPipeline(Args &&...args);

    private:
        TcpSocket socket_;
        unique_ptr<PipelineType> pipeline_;
    };

    template<PacketType T>
    AbstractChannel<T>::AbstractChannel(TcpSocket &&socket)
        : socket_(std::move(socket)) {
    }

    template<PacketType T>
    AbstractChannel<T>::~AbstractChannel() {
    }

    template<PacketType T>
    ChannelOutboundInvoker<T>::PipelineType *AbstractChannel<T>::GetPipeline() const {
        return pipeline_.get();
    }

    template<PacketType T>
    template<class Type, class ... Args>
    requires std::derived_from<Type, Pipeline<ChannelHandler<T>>>
    void AbstractChannel<T>::SetPipeline(Args &&...args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Type>(this, std::forward<Args>(args)...);
    }
}
