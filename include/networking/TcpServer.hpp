#pragma once

#include "Socket.hpp"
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
        TcpServer(uint16_t port) : port(port){
            sockaddr_in hint{};
            hint.sin_family = AF_INET; //ipv4
            hint.sin_port = htons(this->port);
            hint.sin_addr.s_addr = htonl(INADDR_LOOPBACK); //this permits IPV4s only on local host

            int result = ::bind(serverSocket.getfd(), reinterpret_cast<sockaddr*>(&hint), sizeof(hint)); //the reinterpret_cast<sockaddr*> type casts it to a ptr
            if(result < 0){
                throw std::system_error(errno, std::generic_category(), "Socket binding failed");
            }
        }

        ~TcpServer() = default; //normal destructor, no explicit actions.

        void listen(int backlog = 128){ //default param if none is applied of 128
            int result = ::listen(serverSocket.getfd(), backlog); //always -1 if failed
            if(result < 0){
                throw std::system_error(errno, std::generic_category(), "failed to listen on the bound socket");
            }
        }

        Socket accept(){
            int result = ::accept(serverSocket.getfd(), nullptr, nullptr);
            if(result < 0){
                throw std::system_error(errno, std::generic_category(), "failed to accept connection to server internal socket");
            }
            return Socket(result);
        }
};