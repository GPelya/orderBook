#pragma once

#include <tuple>
#include <variant>

namespace Meta {

    template<class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };

    template <typename Tuple>
    struct ToPointerVariant;

    template <typename... Args>
    struct ToPointerVariant<std::tuple<Args...>> {
        using type = std::variant<std::monostate, const Args*...>;
    };
}