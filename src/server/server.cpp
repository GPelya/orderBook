#include <thread>
#include <ranges>
#include <algorithm>
#include <concepts>
#include <expected>

#include "util/mmapFile.hpp"
#include "util/monotonicTimer.hpp"
#include "data.hpp"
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
        return Protocol::sendAllData(socket, data);
    }).or_else([](DataTransfer::Error error) -> DataTransfer::EmptyResult{
        DataTransfer::Helpers::printError(error);
        return std::unexpected{error};
    });

    return 0;
}