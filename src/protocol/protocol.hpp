#pragma once

#include <thread>
#include <cstring>

#include "dataTransfer/dataTransferInterface.hpp"
// #include "util/busyWait.hpp"

namespace Protocol
{
    template<typename T>
    concept CDataProvider = requires(T&& provider) {
        { std::forward<T>(provider)([](std::span<const std::byte>) { return true; }) } -> std::same_as<void>;
    };

    template<typename T>
    concept CDataConsumer = requires(T&& provider, std::span<const std::byte> data) {
        { std::forward<T>(provider)(data) } -> std::same_as<void>;
    };

    using EmptyResult = typename DataTransfer::EmptyResult;

    constexpr auto NEXT_MARK = std::string_view("!NEXT!");

    // need to use  MTU = 1472 * 10; // 512 1472 (max Ethernet) packet size
    auto receiveData(DataTransfer::CClient auto& client, CDataConsumer auto&& dataConsumer) -> EmptyResult
    {
        std::string_view sv("Start!");

        static constexpr size_t MAX_UDP_SIZE = 65507zu;
        std::array<std::byte, MAX_UDP_SIZE> buffer{};

        EmptyResult result;
        bool isStop = false;

        while(!isStop && result)
        {
            result = client.send({reinterpret_cast<const std::byte*>(NEXT_MARK.data()), NEXT_MARK.size()})
                .and_then([&](size_t){
                    return client.receive(buffer);
                }).and_then([&](size_t size) -> EmptyResult{
                    if (size == 0)
                    {
                        isStop = true;
                        return {};
                    }

                    dataConsumer(std::span<const std::byte>{buffer.data(), size});
                    return {};
                });
        }

        return result;
    }

    auto sendData(DataTransfer::CServer auto& server, CDataProvider auto&& dataProvider) -> EmptyResult
    {
        using ServerType = std::remove_cvref_t<decltype(server)>;
        using ReceiveResult = DataTransfer::ReceiveResult<typename ServerType::ClientAddress>;

        std::cout << "Start server!" << std::endl;

        EmptyResult result;
        bool isStop = false;
        typename ServerType::ClientAddress clientAddress{};

        dataProvider([&](std::span<const std::byte> data) -> bool{
            std::array<std::byte, 1024> command;
            result = server.receive(command)
                .and_then([&](ReceiveResult&& receiveResult) -> EmptyResult{
                    clientAddress = receiveResult.clientAddress;
                    const size_t size = receiveResult.size;
                    if (size == 0)
                    {
                        isStop = true;
                        return EmptyResult{};
                    }

                    const bool isNext = (size == NEXT_MARK.size()) && std::string_view((const char*)command.data(), size) == NEXT_MARK;
                    if (isNext)
                    {
                        return server.send(data, receiveResult.clientAddress).transform([](auto&&){});
                    }

                    return EmptyResult{};
                });
            return result && !isStop;
        });

        // empty packed - end mark
        if (result && !isStop && (clientAddress != typename ServerType::ClientAddress{}))
        {
            result = server.send({}, clientAddress).transform([](auto&&){});
        }

        return result;
    }
}