#pragma once

enum class MessageType{
    RegisterWorker,
    RegisterClient,
    HeartBeat,
    SubmitJob,
    AssignJob,
    JobStatus,
    JobResult,
    Error,
    Unknown
};