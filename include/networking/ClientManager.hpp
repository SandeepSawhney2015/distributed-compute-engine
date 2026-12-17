#pragma once

#include <unordered_map>
#include <mutex>
#include "Socket.hpp"
#include <memory>
#include <string>
#include <iostream>
#include <vector>

class ClientManager{
    private:
        std::unordered_map<int, std::shared_ptr<Socket>> clients;
        std::mutex clientMutex;
    public:
        void addClient(std::shared_ptr<Socket> client){
            int fd = client->getfd();
            std::lock_guard<std::mutex> lock(clientMutex);
            clients[fd] = client;
        }

        void removeClient(int fd){
            std::lock_guard<std::mutex> lock(clientMutex);
            clients.erase(fd);
        }

        void sendToClient(int fd, const std::string& message){
            std::shared_ptr<Socket> cl;
            {
                std::lock_guard<std::mutex> lock(clientMutex);
                auto x = clients.find(fd);
                if(x == clients.end()){
                    std::cout << "**[Client " << fd << " not found]**" << std::endl;
                    return;
                }

                cl = x->second;
            }
            cl->sendAll(message.data(), message.size());
        }

        void broadcast(const std::string& message){
            std::vector<std::shared_ptr<Socket>> clientsTemp;
            {
                std::lock_guard<std::mutex> lock(clientMutex);
                for(const auto& i : clients){
                    clientsTemp.push_back(i.second);
                }
            }
            for(const auto& i : clientsTemp){
                i->sendAll(message.data(), message.size());
            }
        }
};