#pragma once

#include <unordered_map>
#include <mutex>
#include "../Socket/Socket.hpp"
#include <memory>
#include <string>
#include <iostream>
#include <vector>
#include "../WorkerInfo.hpp"
#include <optional>
#include <chrono>

class WorkerManager{
    private:
        std::unordered_map<int, WorkerInfo> workers;
        std::mutex workerMutex;
    public:
        bool addWorker(int fd, const std::string& name);
        bool removeWorker(int fd);
        bool updateHeartbeat(const int& fd);
        bool setBusy(const int& fd, bool busy);
        std::vector<WorkerInfo> getAvailableWorkers();
        std::optional<WorkerInfo> getWorker(int fd);
};
