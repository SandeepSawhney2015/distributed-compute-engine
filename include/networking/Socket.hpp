#pragma once

#include <sys/socket.h>
#include <unistd.h>
#include <system_error>
#include <cerrno>
#include <stdexcept>
#include <mutex>

class Socket{
    private:
        int fd; //operating sys socket file descriptor (fd)
        std::mutex sendMutex;
    
    public:
        Socket(){
            fd = socket(AF_INET, SOCK_STREAM, 0); // this creates a socket of IPv4 (first arg), reliable connection (second arg), and lets the os select the TCP based on arg 1 and 2
            if(fd == -1){
                throw std::system_error(errno, std::generic_category(), "Socket creation failed");
            } 
        }

        explicit Socket(int existingFd){
            if(existingFd < 0){
                throw std::invalid_argument("Invalid socket file descriptor");
            }
            fd = existingFd;
        }

        ~Socket(){
            if(fd != -1){close(fd);} //closes that specific, valid socket
        }

        int getfd() const {
            return fd;
        }

        Socket(const Socket&) = delete;
        Socket& operator=(const Socket&) = delete;

        Socket(Socket&& rhs) noexcept { //this will transfer ownership of that file descriptor between 2 sockets, move constructor
            fd = rhs.fd;
            rhs.fd = -1;
        }

        Socket& operator=(Socket&& rhs) noexcept{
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

        ssize_t receive(void* buffer, size_t length){
            auto result = ::recv(fd, buffer, length, 0);
            if(result < 0 and errno == EINTR){
                throw std::system_error(errno, std::generic_category(), "unable to receive data");
            }
            return result;
        }

        ssize_t send(const void* buffer, size_t length){
            auto result = ::send(fd, buffer, length, 0);
            if(result < 0 and errno == EINTR){
                throw std::system_error(errno, std::generic_category(), "unable to send data");
            }
            return result;
        }

        void sendAll(const char* buffer, size_t size){
            std::lock_guard<std::mutex> lock(sendMutex);//making this thread safe

            size_t res = 0;
            while(res < size){
                ssize_t sent = send(buffer + res, size - res);
                if(sent < 0){
                    throw std::system_error(errno, std::generic_category(), "unable to send data fully!!");
                }
                if(sent == 0){
                    throw std::runtime_error("did not send fully!");
                }
                res += sent;
            }
        }
};