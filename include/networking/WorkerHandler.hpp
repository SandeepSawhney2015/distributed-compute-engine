#pragma once

#include <unordered_map>
#include <mutex>
#include "Socket.hpp"
#include <memory>
#include <string>
#include <iostream>
#include <vector>
#include "WorkerInfo.hpp"
#include <optional>

class WorkerManager{
    private:
        std::unordered_map<int, WorkerInfo> workers;
        std::mutex workerMutex;
    public:
        bool addWorker(int fd, const std::string& name){
            std::lock_guard<std::mutex> lock(workerMutex);
            if(workers.find(fd) == workers.end()){
                workers[fd] = {fd, name, false, std::chrono::steady_clock::now()};
            } else {
                return false;
            }
            return true;
        }

        bool removeWorker(int fd){
            std::lock_guard<std::mutex> lock(workerMutex);
            if(workers.find(fd) == workers.end()){
                return false;
            }
            workers.erase(fd);
            return true;
        }

        std::optional<WorkerInfo> getWorker(int fd){
            std::lock_guard<std::mutex> lock(workerMutex);
            if(workers.find(fd) != workers.end()){
                return workers[fd];
            }
            return std::nullopt;
        }
};