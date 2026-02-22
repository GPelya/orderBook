#include <iostream>

#include "dataTransfer/dataTransferInterface.hpp"
#include "dataTransfer/unixUdpSocket/unixUdpSocket.hpp"
#include "protocol/protocol.hpp"
#include "market/orderBook.hpp"
#include "market/processing.hpp"

using ClientSocket = DataTransfer::UnixSocketUdp::ClientSocket;

int main() {

    std::cout << "Start client!" << std::endl;

    // OrderBook (to collect the market data)
    Market::OrderBook orderBook;

    // Connect the the server
    ClientSocket::createClient("127.0.0.1", 8080).and_then([&](ClientSocket&& socket){
        // The connection is successful

        // Receive the ITCH package from the server
        return Protocol::receiveData(socket, [&](auto&& data){
            // A package is received

            //std::cout << "Receive " << data.size() << std::endl;

            // Add the package the the order book
            Market::processing(data, orderBook);
        });
    }).or_else([](DataTransfer::Error error) -> DataTransfer::EmptyResult{
        // One point to processing all errors (catch)
        DataTransfer::Helpers::printError(error);
        return std::unexpected(error);
    });

    return 0;
}