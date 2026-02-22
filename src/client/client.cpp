#include <iostream>
#include <cstring>
#include <array>
#include <span>
#include <ranges>
#include <algorithm>
#include <bit>

#include "dataTransfer/dataTransferInterface.hpp"
#include "dataTransfer/unixUdpSocket/unixUdpSocket.hpp"
#include "util/monotonicTimer.hpp"
#include "data.hpp"
#include "protocol/protocol.hpp"

using ClientSocket = DataTransfer::UnixSocketUdp::ClientSocket;


int main() {

    std::cout << "Start client!" << std::endl;

    ClientSocket::createClient("127.0.0.1", 8080).and_then([&](ClientSocket&& socket){
        return Protocol::processingData(socket, [](auto&&){});
    }).or_else([](DataTransfer::Error error) -> DataTransfer::EmptyResult{
        DataTransfer::Helpers::printError(error);
        return std::unexpected(error);
    });

    return 0;
}