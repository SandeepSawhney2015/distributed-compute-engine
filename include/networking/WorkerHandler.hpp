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
#include <chrono>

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

        bool updateHeartbeat(const int& fd){
            std::lock_guard<std::mutex> lock(workerMutex);
            if(workers.find(fd) != workers.end()){
                workers[fd].lastHeartBeat = std::chrono::steady_clock::now();
                return true;
            }
            return false;
        }

        bool setBusy(const int& fd, bool busy){
            std::lock_guard<std::mutex> lock(workerMutex);
            if(workers.find(fd) != workers.end()){
                workers[fd].busy = busy;
                return true;
            }
            return false;
        }

        std::vector<WorkerInfo> getAvailableWorkers(){
            std::vector<WorkerInfo> workersTemp;
            std::vector<WorkerInfo> returnInfo;
            {
                std::lock_guard<std::mutex> lock(workerMutex);
                for(const auto& i : workers){
                    workersTemp.push_back(i.second);
                }//temporarily save the snapshot be4 further changes for the desired grab time
            }
            for(const auto& i : workersTemp){
                if(!i.busy){
                    returnInfo.push_back(i);
                }
            }
            return returnInfo;
        }

        std::optional<WorkerInfo> getWorker(int fd){
            std::lock_guard<std::mutex> lock(workerMutex);
            if(workers.find(fd) != workers.end()){
                return workers[fd];
            }
            return std::nullopt;
        }
};