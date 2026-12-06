#pragma once

#include "ClientManager.hpp"
#include <string>

enum ClientCmdType{
    Send,
    Broadcast
};

struct CreateClientCmdType{
    ClientCmdType operator()(const std::string& cmd){
        if(cmd == "send"){
            return ClientCmdType::Send;
        }
        return ClientCmdType::Broadcast;
    }
};