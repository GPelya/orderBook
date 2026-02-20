#pragma once

#include <thread>
#include <cstring>

#include "dataTransfer/dataTransfer.hpp"

namespace Protocol
{
    using EmptyResult = typename DataTransfer::EmptyResult;

    auto processingData(DataTransfer::CClient auto& client, auto&& processFn) -> EmptyResult
    {
        std::string_view sv("Start!");

        std::array<std::byte, sizeof(uint64_t)> bufferLen{};

        return client.send({reinterpret_cast<const std::byte*>(sv.data()), sv.size()})
            .and_then([&](size_t){
                return client.receive(bufferLen);
            })
            .and_then([&](size_t&&)-> EmptyResult{

                uint64_t dataLength = std::bit_cast<uint64_t>(bufferLen);

                std::cout << "Received dataLength: " << dataLength << std::endl;

                size_t dataReceived = 0;

                std::cout << "Start receiving..." << std::endl;

                auto result = MonotonicTimer<>::measure("Receive data", [&]() -> EmptyResult{
                    ssize_t received  = {};
                    do
                    {
                        std::array<std::byte, MTU> buffer{};

                        const auto result = client.receive(buffer)
                            .and_then([&](size_t&& size) -> std::expected<bool, DataTransfer::Error>{

                            const auto stopMark = std::string_view("Stop!");
                            const bool isStop = (size == stopMark.size())
                                && std::string_view((const char*)buffer.data(), size) == stopMark;
                            if (isStop)
                            {
                                return false;
                            }

                            dataReceived += size;


                            //client.send()

                            return true;
                        });

                        if (!result)
                        {
                            return std::unexpected(result.error());
                        }

                        if (!result.value())
                        {
                            return {};
                        }

                    } while (true);

                    return {};
                });

                const double lostRate =  (1 - (double(dataReceived) / dataLength)) * 100;

                std::cout << "Received all data: " << dataReceived << " bytes, lost rate: " << lostRate << "%" << std::endl;

                return result;
            });
    }


    void busyWait(std::chrono::nanoseconds interval) {
        auto start = std::chrono::steady_clock::now();
        while (std::chrono::steady_clock::now() - start < interval) {
            #if defined(__x86_64__)
                __builtin_ia32_pause();
            #endif
        }
    }


    auto sendAllData(DataTransfer::CServer auto& server, std::span<const std::byte> data) -> EmptyResult
    {
        using ServerType = std::remove_cvref_t<decltype(server)>;
        using ReceiveResult = DataTransfer::ReceiveResult<typename ServerType::ClientAddress>;

        std::cout << "Start server!" << std::endl;

        std::array<std::byte, 1024> startCommand;

        return server.receive(startCommand)
            .and_then([&](ReceiveResult&& receiveResult){
                const uint64_t length = data.size();
                auto lengthSpan = std::as_bytes(std::span(&length, 1));

                std::cout << "length: " << *(uint64_t*)lengthSpan.data() << std::endl;

                return server.send(lengthSpan, receiveResult.clientAddress).transform([=](auto&&){ return receiveResult;});
            })
            .and_then([&](ReceiveResult&& receiveResult){
                std::cout << "Start transfer!" << std::endl;

            return MonotonicTimer<>::measure("Send data", [&]() -> EmptyResult{
                auto sent = 0uz;

                EmptyResult result{};

                for(const auto& chunk : data | std::views::chunk(MTU))
                {
                    const auto result = server.send(chunk, receiveResult.clientAddress).and_then([&](size_t size) -> EmptyResult{
                            sent +=  size;
                            return {};
                        });

                    if (!result)
                    {
                        return result;
                    }

                    // busyWait(std::chrono::microseconds{30});
                    // std::this_thread::sleep_for(std::chrono::seconds{0});
                }

                std::cout << "Sent " << sent << " bytes" << std::endl;

                std::this_thread::sleep_for(std::chrono::seconds{1});

                const char* msg = "Stop!";
                std::string_view sv(msg);
                return server.send({reinterpret_cast<const std::byte*>(sv.data()), sv.size()}, receiveResult.clientAddress).transform([](auto&&){});
            });
        });
    }
}