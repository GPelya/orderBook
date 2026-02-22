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

    // reade ITCH50 file
    const char* filepath = "07302019.NASDAQ_ITCH50";
    auto mmapFile = MmapFile::create(filepath);
    if (!mmapFile)
    {
        return -1;
    }

    auto data = mmapFile->getData();
    using ServerSocket = DataTransfer::UnixSocketUdp::ServerSocket;

    // create server socket
    ServerSocket::createServer(8080).and_then([&](ServerSocket&& socket){

        // the socket is created !
        DataTransfer::EmptyResult result;
        std::span<const std::byte> buffer = data;

        // Send data th the socket
        result = Protocol::sendData(socket, [&](auto&& sender){

                // it is called when the next data is required (client requests by 'NEXT' package)

                // foreach ITCH packages from the fle
                while (result && buffer.size() >= 3) {

                // first two bytes is len of current
                const uint16_t len = std::byteswap(*reinterpret_cast<const uint16_t*>(buffer.data()));

                if (2u + len > buffer.size()) {
                    std::cout << "Warning: Incomplete packet at the end of file" << std::endl;
                    break;
                }

                // send the data (ITCH package) to client ITCH package, skeep 2 byte of the package size
                // build the order book, skeep two firs byte of the package size
                sender(buffer.subspan(2, len));

                // offset to the next the package in the mem file
                buffer = buffer.subspan(2 + len);
            }

        });

        return result;

    }).or_else([](DataTransfer::Error error) -> DataTransfer::EmptyResult{
        // One point to processing all errors (catch)
        DataTransfer::Helpers::printError(error);
        return std::unexpected{error};
    });

    return 0;
}