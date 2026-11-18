#pragma once

#include "actor/async/CompletionHandler.h"

#include <concepts>
#include <exception>
#include <functional>
#include <utility>


namespace uranus::actor::async {

    template<class... Results, class Initiate, class... Args>
    requires std::invocable<Initiate, CompletionHandler<Results...>, Args...>
    Awaitable<detail::CompletionResult<Results...>> asyncInitiate(Initiate init, Args... args) {
        co_await [&](auto *promise) {
            std::invoke(std::move(init), CompletionHandler<Results...>{*promise}, std::move(args)...);
        };

        std::unreachable();

#if defined(_MSC_VER) && !defined(__clang__)
        co_return []() -> detail::CompletionResult<Results...> {
            std::terminate();
        }();
#endif
    };
}
