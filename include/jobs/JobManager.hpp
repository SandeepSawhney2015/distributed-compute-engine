#pragma once

#include "JobStatus.hpp"
#include "JobInfo.hpp"
#include <unordered_map>
#include <cstdint>
#include <mutex> //thread safety
#include <queue>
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
};