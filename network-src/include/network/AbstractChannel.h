#pragma once

#include "Channel.h"
#include "ChannelOutboundInvoker.h"

#include <common/DefaultAttributeMap.h>
#include <memory>
#include <string>

namespace uranus::network {

    using std::unique_ptr;
    using std::make_unique;

    inline const auto kChannelKey = AttributeKey<std::string>();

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

        [[nodiscard]] TcpSocket &GetSocket() { return socket_; }

        [[nodiscard]] IPAddress GetRemoteAddress() const noexcept override;
        [[nodiscard]] uint16_t GetRemotePort() const noexcept override;

    private:
        TcpSocket socket_;
        unique_ptr<PipelineType> pipeline_;
    };

    template<PacketType T>
    AbstractChannel<T>::AbstractChannel(TcpSocket &&socket)
        : socket_(std::move(socket)) {

        const auto duration = std::chrono::system_clock::now().time_since_epoch();
        const auto count = std::chrono::duration_cast<std::chrono::seconds>(duration).count();

#ifdef URANUS_SSL
        const auto key = std::format("{}-{}", socket_.next_layer().remote_endpoint().address().to_string(), count);
#else
        const auto key = std::format("{}-{}", socket_.remote_endpoint().address().to_string(), count);
#endif

        SetAttribute(kChannelKey, key);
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

    template<PacketType T>
    IPAddress AbstractChannel<T>::GetRemoteAddress() const noexcept {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().address();
#else
        return socket_.remote_endpoint().address();
#endif
    }

    template<PacketType T>
    uint16_t AbstractChannel<T>::GetRemotePort() const noexcept {
#ifdef URANUS_SSL
        return socket_.next_layer().remote_endpoint().port();
#else
        return socket_.remote_endpoint().port();
#endif
    }
}
