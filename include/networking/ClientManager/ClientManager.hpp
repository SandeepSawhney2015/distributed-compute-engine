#pragma once

#include <unordered_map>
#include <mutex>
#include "../Socket/Socket.hpp"
#include <memory>
#include <string>
#include <iostream>
#include <vector>
#include "../ClientInfo.hpp"
#include "../ClientRole.hpp"

class ClientManager{
    private:
        std::unordered_map<int, ClientInfo> clients;
        std::mutex clientMutex;
    public:
        void addClient(std::shared_ptr<Socket> client);
        void removeClient(int fd);
        void sendToClient(int fd, const std::string& message);
        void broadcast(const std::string& message);
        bool registerClient(int fd, ClientRole role);
        ClientRole getRole(int fd);
};
