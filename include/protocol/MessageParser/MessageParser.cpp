#include "MessageParser.hpp"
#include "../MessageType.hpp"
#include <string>
#include <unordered_map>
#include <sstream>

using namespace std;

ParsedMessage parseMessage(const string message){
    ParsedMessage pm;
    static const unordered_map<string, MessageType> types {
        {"REGISTER_WORKER", MessageType::RegisterWorker},
        {"REGISTER_CLIENT", MessageType::RegisterClient},
        {"HEARTBEAT", MessageType::HeartBeat},
        {"SUBMIT_JOB", MessageType::SubmitJob},
        {"ASSIGN_JOB", MessageType::AssignJob},
        {"JOB_STATUS", MessageType::JobStatus},
        {"JOB_RESULT", MessageType::JobResult},
        {"ERROR", MessageType::Unknown}
    };
    size_t firstSpace = message.find(' ');
    string command = message.substr(0, firstSpace);
    auto it = types.find(command);
    if(it != types.end()){
        pm.tp = it->second;
    } else {
        pm.tp = MessageType::Unknown;
    }
    if(firstSpace != string::npos){
        pm.payload = message.substr(firstSpace + 1);
    } else {
        pm.payload = "";
    }
    return pm;
}
