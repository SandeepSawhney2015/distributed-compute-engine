#include "ClientManager.hpp"
#include "../Socket/Socket.hpp"
#include "../ClientInfo.hpp"
#include "../ClientRole.hpp"
#include <unordered_map>
#include <mutex>
#include <memory>
#include <string>
#include <iostream>
#include <vector>
#include <stdexcept>

using namespace std;

void ClientManager::addClient(shared_ptr<Socket> client){
    int fd = client->getfd();
    lock_guard<mutex> lock(clientMutex);
    clients[fd] = {client, ClientRole::Unregistered};
}

void ClientManager::removeClient(int fd){
    lock_guard<mutex> lock(clientMutex);
    clients.erase(fd);
}

void ClientManager::sendToClient(int fd, const string& message){
    shared_ptr<Socket> cl;
    {
        lock_guard<mutex> lock(clientMutex);
        auto x = clients.find(fd);
        if(x == clients.end()){
            cout << "**[Client " << fd << " not found]**" << endl;
            return;
        }

        cl = x->second.socket;
    }
    cl->sendAll(message.data(), message.size());
}

void ClientManager::broadcast(const string& message){
    vector<shared_ptr<Socket>> clientsTemp;
    {
        lock_guard<mutex> lock(clientMutex);
        for(const auto& i : clients){
            clientsTemp.push_back(i.second.socket);
        }
    }
    for(const auto& i : clientsTemp){
        i->sendAll(message.data(), message.size());
    }
}

bool ClientManager::registerClient(int fd, ClientRole role){
    lock_guard<mutex> lock(clientMutex);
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

ClientRole ClientManager::getRole(int fd){
    lock_guard<mutex> lock(clientMutex);//lock down the clients unordered map so that we can access/manipulate without overriding other actions
    if(clients.find(fd) != clients.end()){
        return clients[fd].role;
    }
    throw runtime_error("Client not found");
}
