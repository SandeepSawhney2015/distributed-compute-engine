#pragma once

#include <unordered_map>
#include <mutex>
#include "Socket.hpp"
#include <memory>
#include <string>
#include <iostream>
#include <vector>
#include "ClientInfo.hpp"

class ClientManager{
    private:
        std::unordered_map<int, ClientInfo> clients;
        std::mutex clientMutex;
    public:
        void addClient(std::shared_ptr<Socket> client){
            int fd = client->getfd();
            std::lock_guard<std::mutex> lock(clientMutex);
            clients[fd] = {client, ClientRole::Unregistered};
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

                cl = x->second.socket;
            }
            cl->sendAll(message.data(), message.size());
        }

        void broadcast(const std::string& message){
            std::vector<std::shared_ptr<Socket>> clientsTemp;
            {
                std::lock_guard<std::mutex> lock(clientMutex);
                for(const auto& i : clients){
                    clientsTemp.push_back(i.second.socket);
                }
            }
            for(const auto& i : clientsTemp){
                i->sendAll(message.data(), message.size());
            }
        }

        bool registerClient(int fd, ClientRole role){
            std::lock_guard<std::mutex> lock(clientMutex);
            if(clients.find(fd) == clients.end()){
                return false;
            }
            auto it = clients.find(fd);
            if(it->second.role != ClientRole::Unregistered){
                return false;
            }
            clients[fd].role = role;
            return true;
        }

        ClientRole getRole(int fd){
            std::lock_guard<std::mutex> lock(clientMutex);//lock down the clients unordered map so that we can access/manipulate without overriding other actions
            if(clients.find(fd) != clients.end()){
                return clients[fd].role;
            }
            throw std::runtime_error("Client not found");
        }
};