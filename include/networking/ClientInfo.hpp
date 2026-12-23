#pragma once

#include "ClientRole.hpp"
#include <memory>
#include "Socket/Socket.hpp"

struct ClientInfo{
    std::shared_ptr<Socket> socket;
    ClientRole role = ClientRole::Unregistered; //innit all the clients are unregistered, once entry we will define who they are
};