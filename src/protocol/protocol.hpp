#pragma once

#include <thread>
#include <cstring>

#include "dataTransfer/dataTransferInterface.hpp"
// #include "util/busyWait.hpp"

namespace Protocol
{
    // concept for data provider (a server uses to send data)
    template<typename T>
    concept CDataProvider = requires(T&& provider) {
        { std::forward<T>(provider)([](std::span<const std::byte>) { return true; }) } -> std::same_as<void>;
    };

    // concept for data consumer (a client uses to receive data)
    template<typename T>
    concept CDataConsumer = requires(T&& provider, std::span<const std::byte> data) {
        { std::forward<T>(provider)(data) } -> std::same_as<void>;
    };

    using EmptyResult = typename DataTransfer::EmptyResult;

    constexpr auto NEXT_MARK = std::string_view("!NEXT!");

    // need to use  MTU = 1472 * 10; // 512 1472 (max Ethernet) packet size, need bufferization !!!

    // use by client to receive data from sever (client is socket is connected with the server)
    auto receiveData(DataTransfer::CClient auto& client, CDataConsumer auto&& dataConsumer) -> EmptyResult
    {
        static constexpr size_t MAX_UDP_SIZE = 65507zu; // max UDP size (not good) in the stack
        std::array<std::byte, MAX_UDP_SIZE> buffer{};

        EmptyResult result;

        // flag of the server sent stop (there it not more the data) !
        bool isStop = false;

        while(!isStop && result)
        {
            // send 'NEXT' mark to the server
            result = client.send({reinterpret_cast<const std::byte*>(NEXT_MARK.data()), NEXT_MARK.size()})
                .and_then([&](size_t){
                    // get data from the server
                    return client.receive(buffer);
                }).and_then([&](size_t size) -> EmptyResult{

                    // if size of the data pack is 0 it is command from the server that the data is finished (no mere data)
                    if (size == 0)
                    {
                        isStop = true;
                        return {};
                    }

                    // pass the data to the data consumer
                    dataConsumer(std::span<const std::byte>{buffer.data(), size});
                    return {};
                });
        }

        return result;
    }

    // use on the server to send data to the client (server  is server socket)
    auto sendData(DataTransfer::CServer auto& server, CDataProvider auto&& dataProvider) -> EmptyResult
    {
        using ServerType = std::remove_cvref_t<decltype(server)>;
        using ReceiveResult = DataTransfer::ReceiveResult<typename ServerType::ClientAddress>;

        std::cout << "Start server!" << std::endl;

        EmptyResult result;
        // client asked to stop the transfering
        bool isStop = false;
        typename ServerType::ClientAddress clientAddress{};

        // receive data from the data provider
        dataProvider([&](std::span<const std::byte> data) -> bool{
            std::array<std::byte, 1024> command;
            // receive command from client
            result = server.receive(command)
                .and_then([&](ReceiveResult&& receiveResult) -> EmptyResult{
                    clientAddress = receiveResult.clientAddress;
                    const size_t size = receiveResult.size;

                    // is is empty command, client wants to brake the data transfering
                    if (size == 0)
                    {
                        isStop = true;
                        return EmptyResult{};
                    }

                    // this command is 'NEXT' the client wants to receive nex data packege
                    const bool isNext = (size == NEXT_MARK.size()) && std::string_view((const char*)command.data(), size) == NEXT_MARK;
                    if (isNext)
                    {
                        // send the data (which was received from the data provider) to the client
                        return server.send(data, receiveResult.clientAddress).transform([](auto&&){});
                    }

                    return EmptyResult{};
                });
            return result && !isStop;
        });

        // send empty packed to the client- the end mark (no more data)
        if (result && !isStop && (clientAddress != typename ServerType::ClientAddress{}))
        {
            result = server.send({}, clientAddress).transform([](auto&&){});
        }

        return result;
    }
}