#pragma once

#include <concepts>
#include <cstdint>

namespace Market
{
    // Interface to build the order book from ITCH messages (see itch50.hpp)
    template <typename T>
    concept CMarketState = requires(T s, uint64_t ref, uint64_t newRef, uint32_t shares, uint32_t price, uint16_t locate, char side) {
        { s.add(ref, shares, price, locate, side) } -> std::same_as<void>;
        { s.executed(ref, shares) } -> std::same_as<void>;
        { s.executedWithPrice(ref, shares, price) } -> std::same_as<void>;
        { s.cancel(ref, shares) } -> std::same_as<void>;
        { s.deleteOrder(ref) } -> std::same_as<void>;
        { s.replace(ref, newRef, shares, locate, price) } -> std::same_as<void>;
    };
}