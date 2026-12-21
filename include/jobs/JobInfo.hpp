#pragma once

#include "JobStatus.hpp"
#include <cstdint>
#include <optional>
#include <string>

struct JobInfo{
    std::uint64_t jobId;
    int clientFd;
    std::optional<int> workerFd; //if there is a worker
    std::string payload;
    JobStatus status;
    std::string result;
};