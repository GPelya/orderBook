#include <thread>
#include <ranges>
#include <algorithm>
#include <concepts>
#include <expected>

#include "util/mmapFile.hpp"
#include "util/monotonicTimer.hpp"
#include "dataTransfer/dataTransferInterface.hpp"
#include "dataTransfer/unixUdpSocket/unixUdpSocket.hpp"
#include "protocol/protocol.hpp"

int main() {

    const char* filepath = "07302019.NASDAQ_ITCH50";
    auto mmapFile = MmapFile::create(filepath);
    if (!mmapFile)
    {
        return -1;
    }

    auto data = mmapFile->getData();
    using ServerSocket = DataTransfer::UnixSocketUdp::ServerSocket;

    ServerSocket::createServer(8080).and_then([&](ServerSocket&& socket){
        DataTransfer::EmptyResult result;
        std::span<const std::byte> buffer = data;

        result = Protocol::sendData(socket, [&](auto&& sender){
                while (result && buffer.size() >= 3) {
                const uint16_t len = std::byteswap(*reinterpret_cast<const uint16_t*>(buffer.data()));

                if (2u + len > buffer.size()) {
                    std::cout << "Warning: Incomplete packet at the end of file" << std::endl;
                    break;
                }

                sender(std::span<const std::byte>{buffer.data() + 2u, len});

                buffer = buffer.subspan(2 + len);
            }

        });

        return result;

    }).or_else([](DataTransfer::Error error) -> DataTransfer::EmptyResult{
        DataTransfer::Helpers::printError(error);
        return std::unexpected{error};
    });

    return 0;
}