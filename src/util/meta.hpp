#pragma once

#include <tuple>
#include <variant>

// metadata helpers
namespace Meta {

    // helper to use std::visit by one set of lambdas
    template<class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };

    // tuple to variant
    template <typename Tuple>
    struct ToPointerVariant;

    template <typename... Args>
    struct ToPointerVariant<std::tuple<Args...>> {
        using type = std::variant<std::monostate, const Args*...>;
    };
}