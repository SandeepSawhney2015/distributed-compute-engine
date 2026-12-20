#pragma once

#include "ClientRole.hpp"
#include <string>
#include <chrono> // this is for live time tracking

struct WorkerInfo{
    int fd;
    std::string name;
    bool busy = false;
    std::chrono::steady_clock::time_point lastHeartBeat;  //stores specific timestamps
};