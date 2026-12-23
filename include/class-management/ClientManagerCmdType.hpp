#pragma once

#include "../networking/ClientManager/ClientManager.hpp"
#include <string>

enum ClientCmdType : char{ //saves on space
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