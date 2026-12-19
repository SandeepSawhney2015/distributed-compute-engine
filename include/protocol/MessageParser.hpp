#pragma once

#include "MessageType.hpp"
#include <string>
#include <unordered_map>
#include <sstream>


struct ParsedMessage{
    MessageType tp;
    std::string payload;
};

inline ParsedMessage parseMessage(const std::string message){
    ParsedMessage pm;
    static const std::unordered_map<std::string, MessageType> types {
        {"REGISTER_WORKER", MessageType::RegisterWorker},
        {"REGISTER_CLIENT", MessageType::RegisterClient},
        {"HEARTBEAT", MessageType::HeartBeat},
        {"SUBMIT_JOB", MessageType::SubmitJob},
        {"ASSIGN_JOB", MessageType::AssignJob},
        {"JOB_STATUS", MessageType::JobStatus},
        {"JOB_RESULT", MessageType::JobResult},
        {"ERROR", MessageType::Unknown}
    };
    std::size_t firstSpace = message.find(' ');
    std::string command = message.substr(0, firstSpace);
    auto it = types.find(command);
    if(it != types.end()){
        pm.tp = it->second;
    } else {
        pm.tp = MessageType::Unknown;
    }
    if(firstSpace != std::string::npos){
        pm.payload = message.substr(firstSpace + 1);
    } else {
        pm.payload = "";
    }
    return pm;
}