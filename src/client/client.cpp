#include <iostream>

#include "dataTransfer/dataTransferInterface.hpp"
#include "dataTransfer/unixUdpSocket/unixUdpSocket.hpp"
#include "protocol/protocol.hpp"
#include "market/orderBook.hpp"
#include "market/processing.hpp"

using ClientSocket = DataTransfer::UnixSocketUdp::ClientSocket;

int main() {

    std::cout << "Start client!" << std::endl;

    Market::OrderBook marketState;

    ClientSocket::createClient("127.0.0.1", 8080).and_then([&](ClientSocket&& socket){
        return Protocol::receiveData(socket, [&](auto&& data){
            std::cout << "Receive " << data.size() << std::endl;
            Market::processing(data, marketState);
        });
    }).or_else([](DataTransfer::Error error) -> DataTransfer::EmptyResult{
        DataTransfer::Helpers::printError(error);
        return std::unexpected(error);
    });

    return 0;
}