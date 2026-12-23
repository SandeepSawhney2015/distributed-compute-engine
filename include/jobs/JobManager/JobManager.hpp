#pragma once

#include "../JobStatus.hpp"
#include "../JobInfo.hpp"
#include <unordered_map>
#include <cstdint>
#include <mutex> //thread safety
#include <queue>
#include <optional>
#include <string>

class JobManager{
    private:
        std::unordered_map<uint64_t, JobInfo> jobs;
        std::queue<uint64_t> pendingJobs;
        std::mutex jobMutex;
        uint64_t nextJobId = 0;
    public:
        uint64_t submitJob(std::string payload, int clientFd);
        std::optional<JobInfo> getJob(const uint64_t& id);
        std::optional<JobInfo> peekNextJob();
        bool assignJob(uint64_t jobId, int workerFd);
        bool completeJob(uint64_t jobId, int workerFd, const std::string& result);
        bool failJob(uint64_t jobId, int workerFd);
};
