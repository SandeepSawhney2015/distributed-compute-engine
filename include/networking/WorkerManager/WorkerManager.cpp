#include "WorkerManager.hpp"
#include "../WorkerInfo.hpp"
#include <unordered_map>
#include <mutex>
#include <string>
#include <vector>
#include <optional>
#include <chrono>

using namespace std;

bool WorkerManager::addWorker(int fd, const string& name){
    lock_guard<mutex> lock(workerMutex);
    if(workers.find(fd) == workers.end()){
        workers[fd] = {fd, name, false, chrono::steady_clock::now()};
    } else {
        return false;
    }
    return true;
}

bool WorkerManager::removeWorker(int fd){
    lock_guard<mutex> lock(workerMutex);
    if(workers.find(fd) == workers.end()){
        return false;
    }
    workers.erase(fd);
    return true;
}

bool WorkerManager::updateHeartbeat(const int& fd){
    lock_guard<mutex> lock(workerMutex);
    if(workers.find(fd) != workers.end()){
        workers[fd].lastHeartBeat = chrono::steady_clock::now();
        return true;
    }
    return false;
}

bool WorkerManager::setBusy(const int& fd, bool busy){
    lock_guard<mutex> lock(workerMutex);
    if(workers.find(fd) != workers.end()){
        workers[fd].busy = busy;
        return true;
    }
    return false;
}

vector<WorkerInfo> WorkerManager::getAvailableWorkers(){
    vector<WorkerInfo> workersTemp;
    vector<WorkerInfo> returnInfo;
    {
        lock_guard<mutex> lock(workerMutex);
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

optional<WorkerInfo> WorkerManager::getWorker(int fd){
    lock_guard<mutex> lock(workerMutex);
    if(workers.find(fd) != workers.end()){
        return workers[fd];
    }
    return nullopt;
}
