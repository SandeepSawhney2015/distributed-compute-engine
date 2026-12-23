#include "JobManager.hpp"
#include "../JobStatus.hpp"
#include "../JobInfo.hpp"
#include <unordered_map>
#include <cstdint>
#include <mutex>
#include <queue>
#include <optional>
#include <string>

using namespace std;

uint64_t JobManager::submitJob(string payload, int clientFd){
    lock_guard<mutex> lock(jobMutex);
    uint64_t jobId = ++nextJobId;
    JobInfo jb = {jobId, clientFd, nullopt, payload, JobStatus::Queued, ""};
    pendingJobs.push(jb.jobId);
    jobs[jobId] = jb;
    return jobId;
}

optional<JobInfo> JobManager::getJob(const uint64_t& id){
    lock_guard<mutex> lock(jobMutex);
    if(jobs.find(id) != jobs.end()){
        return jobs[id];
    }
    return nullopt;
}

optional<JobInfo> JobManager::peekNextJob() {
    lock_guard<mutex> lock(jobMutex);
    if(pendingJobs.size() != 0){
        auto it = jobs.find(pendingJobs.front());
        if(it != jobs.end()){
            return it->second;
        }
    }
    return nullopt;
}

bool JobManager::assignJob(uint64_t jobId, int workerFd){
    lock_guard<mutex> lock(jobMutex);
    auto itJbMap = jobs.find(jobId);
    if(pendingJobs.empty()){
        return false;
    }
    if(itJbMap != jobs.end() and itJbMap->second.status == JobStatus::Queued and pendingJobs.front() == itJbMap->first){
        pendingJobs.pop();
        itJbMap->second.workerFd = workerFd;
        itJbMap->second.status = JobStatus::Running;
        return true;
    }
    return false;
}

bool JobManager::completeJob(uint64_t jobId, int workerFd, const string& result){
    lock_guard<mutex> lock(jobMutex);
    auto itJbMap = jobs.find(jobId);
    if(itJbMap != jobs.end()){
        if(itJbMap->second.status == JobStatus::Running){
            if(itJbMap->second.workerFd == workerFd){
                itJbMap->second.status = JobStatus::Completed;
                itJbMap->second.result = result;
                return true;
            }
        }
    }
    return false;
}

bool JobManager::failJob(uint64_t jobId, int workerFd){
    lock_guard<mutex> lock(jobMutex);
    auto itJbMap = jobs.find(jobId);
    if(itJbMap != jobs.end() and itJbMap->second.status == JobStatus::Running and itJbMap->second.workerFd == workerFd){
        itJbMap->second.status = JobStatus::Failed;
        return true;
    }
    return false;
}
