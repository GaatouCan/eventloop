#pragma once

#include "AbstractChannel.h"

namespace uranus::network {

    template<PacketType T>
    class ChannelAdapter : public AbstractChannel<T>, public std::enable_shared_from_this<ChannelAdapter<T>> {

    public:
        using Type = kClearType<T>;
        using Wrapper = PacketTraits<T>::Wrapper;
        using PipelineType = Pipeline<ChannelHandler<T>>;

        ChannelAdapter() = delete;

        explicit ChannelAdapter(TcpSocket &&socket, size_t outputSize = 0);
        ~ChannelAdapter() override;

        DISABLE_COPY_MOVE(ChannelAdapter)

        void Connect() override;

        [[nodiscard]] ChannelOutboundInvoker<T>::PipelineType *GetPipeline() const override;

        template<class Type, class... Args>
        requires std::derived_from<Type, PipelineType>
        void SetPipeline(Args&&... args);

        void SendPacket(Type *pkt) override;
        void SendPacket(Wrapper &&pkt) override;

        void SendPacketImmediately(Type *pkt) override;
        void SendPacketImmediately(Wrapper &&pkt) override;

    protected:
        awaitable<void> ReadLoop() override;
        awaitable<void> WriteLoop() override;

    private:
        ConcurrentChannel<Wrapper> output_;
        unique_ptr<PipelineType> pipeline_;
    };

    template<PacketType T>
    ChannelAdapter<T>::ChannelAdapter(TcpSocket &&socket, size_t outputSize)
        : AbstractChannel<T>(std::move(socket)),
          output_(this->GetSocket().get_executor(), outputSize) {
    }

    template<PacketType T>
    ChannelAdapter<T>::~ChannelAdapter() {
    }

    template<PacketType T>
    void ChannelAdapter<T>::Connect() {
    }

    template<PacketType T>
    ChannelOutboundInvoker<T>::PipelineType *ChannelAdapter<T>::GetPipeline() const {
        return pipeline_.get();
    }

    template<PacketType T>
    template<class Type, class ... Args>
    requires std::derived_from<Type, Pipeline<ChannelHandler<T>>>
    void ChannelAdapter<T>::SetPipeline(Args &&...args) {
        if (pipeline_ != nullptr)
            return;

        pipeline_ = make_unique<Type>(this, std::forward<Args>(args)...);
    }

    template<PacketType T>
    void ChannelAdapter<T>::SendPacket(Type *pkt) {
        if (pkt == nullptr)
            return;

        Wrapper wrapper(pkt);
        this->SendPacket(std::move(wrapper));
    }

    template<PacketType T>
    void ChannelAdapter<T>::SendPacket(Wrapper &&pkt) {
        if (pkt == nullptr)
            return;

        if (this->IsRunning() && output_.is_open()) {
            output_.try_send_via_dispatch(error_code{}, std::move(pkt));
        }
    }

    template<PacketType T>
    awaitable<void> ChannelAdapter<T>::ReadLoop() {
        // TODO
    }

    template<PacketType T>
    awaitable<void> ChannelAdapter<T>::WriteLoop() {
        // TODO
    }
}
