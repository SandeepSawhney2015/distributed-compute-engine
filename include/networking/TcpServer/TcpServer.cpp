#include "TcpServer.hpp"
#include "../Socket/Socket.hpp"
#include <cstdint>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <system_error>
#include <cerrno>

using namespace std;

TcpServer::TcpServer(uint16_t port) : port(port){
    sockaddr_in hint{};
    hint.sin_family = AF_INET; //ipv4
    hint.sin_port = htons(this->port);
    hint.sin_addr.s_addr = htonl(INADDR_LOOPBACK); //this permits IPV4s only on local host

    int result = ::bind(serverSocket.getfd(), reinterpret_cast<sockaddr*>(&hint), sizeof(hint)); //the reinterpret_cast<sockaddr*> type casts it to a ptr
    if(result < 0){
        throw system_error(errno, generic_category(), "Socket binding failed");
    }
}

void TcpServer::listen(int backlog){
    int result = ::listen(serverSocket.getfd(), backlog); //always -1 if failed
    if(result < 0){
        throw system_error(errno, generic_category(), "failed to listen on the bound socket");
    }
}

Socket TcpServer::accept(){
    int result = ::accept(serverSocket.getfd(), nullptr, nullptr);
    if(result < 0){
        throw system_error(errno, generic_category(), "failed to accept connection to server internal socket");
    }
    return Socket(result);
}
