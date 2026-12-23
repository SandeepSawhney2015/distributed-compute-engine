#include "Socket.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <system_error>
#include <cerrno>
#include <stdexcept>
#include <mutex>

using namespace std;

Socket::Socket(){
    fd = socket(AF_INET, SOCK_STREAM, 0); // this creates a socket of IPv4 (first arg), reliable connection (second arg), and lets the os select the TCP based on arg 1 and 2
    if(fd == -1){
        throw system_error(errno, generic_category(), "Socket creation failed");
    } 
}

Socket::Socket(int existingFd){
    if(existingFd < 0){
        throw invalid_argument("Invalid socket file descriptor");
    }
    fd = existingFd;
}

Socket::~Socket(){
    if(fd != -1){close(fd);} //closes that specific, valid socket
}

int Socket::getfd() const {
    return fd;
}

Socket::Socket(Socket&& rhs) noexcept { //this will transfer ownership of that file descriptor between 2 sockets, move constructor
    fd = rhs.fd;
    rhs.fd = -1;
}

Socket& Socket::operator=(Socket&& rhs) noexcept{
    //this implementation will always close what was there, instead of swapping it around
    if(this != &rhs){
        if(fd != -1){
            close(fd);
        }

        fd = rhs.fd;
        rhs.fd = -1;
    }
    return *this;
}

ssize_t Socket::receive(void* buffer, size_t length){
    auto result = ::recv(fd, buffer, length, 0);
    if(result < 0 and errno == EINTR){
        throw system_error(errno, generic_category(), "unable to receive data");
    }
    return result;
}

ssize_t Socket::send(const void* buffer, size_t length){
    auto result = ::send(fd, buffer, length, 0);
    if(result < 0 and errno == EINTR){
        throw system_error(errno, generic_category(), "unable to send data");
    }
    return result;
}

void Socket::sendAll(const char* buffer, size_t size){
    lock_guard<mutex> lock(sendMutex);//making this thread safe

    size_t res = 0;
    while(res < size){
        ssize_t sent = send(buffer + res, size - res);
        if(sent < 0){
            throw system_error(errno, generic_category(), "unable to send data fully!!");
        }
        if(sent == 0){
            throw runtime_error("did not send fully!");
        }
        res += sent;
    }
}
