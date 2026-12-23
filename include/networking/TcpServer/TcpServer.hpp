#pragma once

#include "../Socket/Socket.hpp"
#include <cstdint>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <system_error>
#include <cerrno>

class TcpServer{
    private:
        Socket serverSocket;
        uint16_t port;
    
    public:
        TcpServer(uint16_t port);
        ~TcpServer() = default; //normal destructor, no explicit actions.

        void listen(int backlog = 128); //default param if none is applied of 128
        Socket accept();
};
