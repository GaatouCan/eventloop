#pragma once

#include <concepts>
#include <type_traits>


namespace uranus::pipeline {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class PipelineHandler {

    public:
        PipelineHandler() = default;
        virtual ~PipelineHandler() = default;

        PipelineHandler(const PipelineHandler &) = delete;
        PipelineHandler &operator=(const PipelineHandler &) = delete;

        PipelineHandler(PipelineHandler &&) noexcept = delete;
        PipelineHandler &operator=(PipelineHandler &&) noexcept = delete;

        [[nodiscard]] virtual int getInboundMask() const { return 0; }
        [[nodiscard]] virtual int getOutboundMask() const { return 0; }
    };

    template<class T>
    concept PipelineHandlerType = std::derived_from<T, PipelineHandler>;
}
