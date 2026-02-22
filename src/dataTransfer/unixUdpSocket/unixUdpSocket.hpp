#pragma once

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <poll.h>
#include <arpa/inet.h>

#include "dataTransfer/dataTransferInterface.hpp"

namespace DataTransfer::UnixSocketUdp{

    // Base class for UNIX socket (client and server)
    class Socket
    {
    public:

        Socket(Socket&& client) noexcept
            :m_sockFd(client.m_sockFd), m_socketAddr(client.m_socketAddr)
        {
            client.m_sockFd = -1;
            client.m_socketAddr = {};
        }

        Socket& operator=(Socket&& client) noexcept
        {
            if (this != &client)
            {
                close();

                m_sockFd = client.m_sockFd;
                m_socketAddr = client.m_socketAddr;

                client.m_sockFd = -1;
                client.m_socketAddr = {};
            }

            return *this;
        }

        ~Socket() noexcept
        {
            close();
        }

        void close() noexcept
        {
            if(m_sockFd != -1){
                ::close(m_sockFd);
            }
        }

    protected:

        Socket(int sockFd, const sockaddr_in& socketAddr)
            :m_sockFd(sockFd), m_socketAddr(socketAddr)
        {
        }

        Socket(const Socket&) = delete;
        Socket& operator =(const Socket&) = delete;

        int m_sockFd = -1;

        sockaddr_in m_socketAddr {
            .sin_family = AF_INET,
            .sin_port = 0,
            .sin_addr = {.s_addr = INADDR_ANY},
            .sin_zero = {0}
        };
    };

    // Client socket - a factory and send/receive implementation
    class ClientSocket : public Socket
    {
    public:

        static std::expected<ClientSocket, Error> createClient(const char* hostIp, uint16_t port)
        {
            const int sockFd = socket(AF_INET, SOCK_DGRAM, 0);
            if (sockFd < 0)
            {
                return std::unexpected{Error{}};
            }

            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons(port);
            addr.sin_addr.s_addr = inet_addr(hostIp);

            return ClientSocket{sockFd, addr};
        }

        auto send(std::span<const std::byte> data) -> std::expected<size_t, Error>
        {
            const ssize_t size = sendto(m_sockFd, data.data(), data.size(), 0, (sockaddr*)&m_socketAddr, sizeof(sockaddr_in));
            if (size < 0)
            {
                return std::unexpected{Error::createError()};
            }
            return static_cast<size_t>(size);
        }

        auto receive(std::span<std::byte> data, std::chrono::milliseconds timeout = {}) -> std::expected<size_t, Error>
        {
            if (timeout.count() > 0)
            {
                pollfd pfd{.fd = m_sockFd, .events = POLLIN, .revents = {}};
                const int ret = poll(&pfd, 1, timeout.count());

                if (ret == 0)
                {
                    return std::unexpected(Error::createTimeout());
                }

                if (ret < 0)
                {
                    return std::unexpected{Error::createError()};
                }
            }

            socklen_t len = sizeof(sockaddr_in);
            const ssize_t size = recvfrom(m_sockFd, data.data(), data.size(), 0, (sockaddr*)&m_socketAddr, &len);

            if (size < 0)
            {
                return std::unexpected{Error::createError()};
            }

            return size;
        }

    private:

        using Socket::Socket;
    };


    // Server socket - a factory and send/receive implementation
    struct ServerSocket : public Socket
    {
    public:

        struct ClientAddress
        {
            bool operator == (const ClientAddress& other) const{
                return std::tie(_sockaddr.sin_addr.s_addr, _sockaddr.sin_port, _sockaddr.sin_family) ==
                    std::tie(other._sockaddr.sin_addr.s_addr, other._sockaddr.sin_port, other._sockaddr.sin_family);
            }

            sockaddr_in _sockaddr = {};
        };

        static std::expected<ServerSocket, Error> createServer(uint16_t port)
        {
            const int sockFd = socket(AF_INET, SOCK_DGRAM, 0);
            if (sockFd < 0)
            {
                return std::unexpected{Error{}};
            }

            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons(port);
            addr.sin_addr.s_addr = INADDR_ANY;

            if (bind(sockFd, (const sockaddr*)&addr, sizeof(addr)) < 0)
            {
                ::close(sockFd);
                return std::unexpected{Error{}};
            }

            return ServerSocket{sockFd, addr};
        }

        using TReceiveResult = ReceiveResult<ClientAddress>;

        auto receive(std::span<std::byte> data, std::chrono::milliseconds timeout = {}) -> std::expected<TReceiveResult, Error>
        {
            if (timeout.count() > 0)
            {
                pollfd pfd{.fd = m_sockFd, .events = POLLIN, .revents = {}};
                const int ret = poll(&pfd, 1, timeout.count());

                if (ret == 0)
                {
                    return std::unexpected(Error::createTimeout());
                }

                if (ret < 0)
                {
                    return std::unexpected{Error::createError()};
                }
            }

            TReceiveResult result;
            socklen_t len = sizeof(sockaddr_in);
            const ssize_t size = recvfrom(m_sockFd, data.data(), data.size(), 0, (sockaddr*)&result.clientAddress, &len);

            if (size < 0)
            {
                return std::unexpected{Error::createError()};
            }

            result.size = static_cast<size_t>(size);

            return result;
        }

        auto send(std::span<const std::byte> data, const ClientAddress& clientAddress) -> std::expected<size_t, Error>
        {
            const ssize_t size = sendto(m_sockFd, data.data(), data.size(), 0, (sockaddr*)&clientAddress._sockaddr, sizeof(sockaddr_in));
            if (size < 0)
            {
                return std::unexpected{Error::createError()};
            }
            return static_cast<size_t>(size);
        }


    private:
        using Socket::Socket;
    };
}