#pragma once

#include "JobStatus.hpp"
#include "JobInfo.hpp"
#include <unordered_map>
#include <cstdint>
#include <mutex> //thread safety
#include <deque>
#include <optional>

class JobManager{
    private:
        std::unordered_map<uint64_t, JobInfo> jobs;
        std::queue<uint64_t> pendingJobs;
        std::mutex jobMutex;
        uint64_t nextJobId = 0;
    public:
        uint64_t submitJob(std::string payload, int clientFd){
            std::lock_guard<std::mutex> lock(jobMutex);
            uint64_t jobId = ++nextJobId;
            JobInfo jb = {jobId, clientFd, std::nullopt, payload, JobStatus::Queued, ""};
            pendingJobs.push(jb.jobId);
            jobs[jobId] = jb;
            return jobId;
        }

        std::optional<JobInfo> getJob(const uint64_t& id){
            std::lock_guard<std::mutex> lock(jobMutex);
            if(jobs.find(id) != jobs.end()){
                return jobs[id];
            }
            return std::nullopt;
        }

        std::optional<JobInfo> peekNextJob() {
            std::lock_guard<std::mutex> lock(jobMutex);
            if(pendingJobs.size() != 0){
                auto it = jobs.find(pendingJobs.front());
                if(it != jobs.end()){
                    return it->second;
                }
            }
            return std::nullopt;
        }

        bool assignJob(uint64_t jobId, int workerFd){
            std::lock_guard<std::mutex> lock(jobMutex);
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

        bool completeJob(uint64_t jobId, int workerFd, const std::string& result){
            
        }
};