#pragma once

#include <span>
#include <concepts>
#include <expected>
#include <chrono>

#include "error.hpp"

namespace DataTransfer
{
    // Expected without a value (void)
    using EmptyResult = std::expected<void, DataTransfer::Error>;

    // Interface for clientAddress (encapsulate a client address for server size, need to sent a response to apopraise client)
    template <typename T>
    concept CClientAddress = requires(const T& obj1, const T& obj2) {
        {obj1 == obj2} -> std::convertible_to<bool>;
    };

    // Interface to the the client side, need to receive and send data to the server
    template <typename T>
    concept CClient = requires(T obj, std::span<std::byte> data, std::span<const std::byte> constData) {
        {obj.send(constData)} -> std::same_as<std::expected<size_t, Error>>;

        {obj.receive(data, std::chrono::milliseconds{})} -> std::same_as<std::expected<size_t, Error>>;
        {obj.receive(data)} -> std::same_as<std::expected<size_t, Error>>;
    };

    // Result of receive data on the server side (clientAddress of the client and size of the data)
    template<CClientAddress ClientAddress>
    struct ReceiveResult{
        ClientAddress clientAddress;
        size_t size;
    };

    // Interface to the the server side, need to receive and send data to the client
    template <typename T, typename ClientAddress = T::ClientAddress>
    concept CServer = CClientAddress<ClientAddress> && requires(T obj, std::span<std::byte> data, std::span<const std::byte> constData, const ClientAddress& clientAddress) {
        {obj.send(constData, clientAddress)} -> std::same_as<std::expected<size_t, Error>>;

        {obj.receive(data, std::chrono::milliseconds{})} -> std::same_as<std::expected<ReceiveResult<ClientAddress>, Error>>;
        {obj.receive(data)} -> std::same_as<std::expected<ReceiveResult<ClientAddress>, Error>>;
    };
}