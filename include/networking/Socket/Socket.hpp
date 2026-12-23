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
        Socket();
        explicit Socket(int existingFd);
        ~Socket();

        int getfd() const;

        Socket(const Socket&) = delete;
        Socket& operator=(const Socket&) = delete;

        Socket(Socket&& rhs) noexcept; //this will transfer ownership of that file descriptor between 2 sockets, move constructor
        Socket& operator=(Socket&& rhs) noexcept;

        ssize_t receive(void* buffer, size_t length);
        ssize_t send(const void* buffer, size_t length);
        void sendAll(const char* buffer, size_t size);
};
