#include "include/networking/TcpServer/TcpServer.hpp"
#include "include/class-management/ClientManagerCmdType.hpp"
#include <iostream>
#include <sstream>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include "include/networking/ClientManager/ClientManager.hpp"
#include "include/jobs/JobManager/JobManager.hpp"
#include "include/networking/WorkerManager/WorkerManager.hpp"
#include <csignal>
#include "include/protocol/MessageParser/MessageParser.hpp"
#include <optional>

using namespace std;

string convertStatus(JobStatus js){
    switch(js){
        case JobStatus::Failed:
            return "Failed";
        case JobStatus::Completed:
            return "Completed";
        case JobStatus::Queued:
            return "Queued";
        case JobStatus::Running:
            return "Running";
        default:
            return "";
    }
}

void routeMessage(
    const std::string& message,
    int clientFd,
    ClientManager& cm,
    WorkerManager& wm,
    JobManager& jm
) {
    ParsedMessage pm = parseMessage(message);

    switch (pm.tp) {
        case MessageType::RegisterWorker: {
            if (!cm.registerClient(clientFd, ClientRole::Worker)) {
                cm.sendToClient(clientFd, "ERROR REGISTRATION_FAILED\n");
                break;
            }

            if (wm.addWorker(clientFd, pm.payload)) {
                cm.sendToClient(clientFd, "WORKER_REGISTERED\n");
            } else {
                cm.sendToClient(clientFd, "ERROR WORKER_REGISTRATION_FAILED\n");
            }
            break;
        }

        case MessageType::RegisterClient: {
            if (cm.registerClient(clientFd, ClientRole::Client)) {
                cm.sendToClient(clientFd, "CLIENT_REGISTERED\n");
            } else {
                cm.sendToClient(clientFd, "ERROR REGISTRATION_FAILED\n");
            }
            break;
        }

        case MessageType::HeartBeat: {
            if (cm.getRole(clientFd) != ClientRole::Worker) {
                cm.sendToClient(clientFd, "ERROR UNAUTHORIZED\n");
                break;
            }

            if (!wm.updateHeartbeat(clientFd)) {
                cm.sendToClient(clientFd, "ERROR WORKER_NOT_FOUND\n");
            }
            break;
        }

        case MessageType::SubmitJob: {
            if (cm.getRole(clientFd) != ClientRole::Client) {
                cm.sendToClient(clientFd, "ERROR UNAUTHORIZED\n");
                break;
            }

            if (pm.payload.empty()) {
                cm.sendToClient(clientFd, "ERROR EMPTY_JOB\n");
                break;
            }

            uint64_t jobId = jm.submitJob(pm.payload, clientFd);

            cm.sendToClient(clientFd,
                "JOB_SUBMITTED " + std::to_string(jobId) + "\n");

            break;
        }

        case MessageType::JobStatus: {
            if (cm.getRole(clientFd) != ClientRole::Client) {
                cm.sendToClient(clientFd, "ERROR UNAUTHORIZED\n");
                break;
            }

            std::istringstream iss(pm.payload);
            uint64_t jobId;

            if (!(iss >> jobId)) {
                cm.sendToClient(clientFd, "ERROR INVALID_JOB_ID\n");
                break;
            }

            auto job = jm.getJob(jobId);

            if (!job.has_value()) {
                cm.sendToClient(clientFd, "ERROR JOB_NOT_FOUND\n");
                break;
            }

            if (job->clientFd != clientFd) {
                cm.sendToClient(clientFd, "ERROR UNAUTHORIZED\n");
                break;
            }

            cm.sendToClient(clientFd,
                "JOB_STATUS " + std::to_string(jobId) + " " +
                convertStatus(job->status) + "\n");

            if (job->status == JobStatus::Completed) {
                cm.sendToClient(clientFd,
                    "JOB_RESULT " + std::to_string(jobId) + " " +
                    job->result + "\n");
            }

            break;
        }

        case MessageType::JobResult: {
            if (cm.getRole(clientFd) != ClientRole::Worker) {
                cm.sendToClient(clientFd, "ERROR UNAUTHORIZED\n");
                break;
            }

            std::istringstream iss(pm.payload);
            uint64_t jobId;
            std::string result;

            if (!(iss >> jobId)) {
                cm.sendToClient(clientFd, "ERROR INVALID_JOB_ID\n");
                break;
            }

            std::getline(iss >> std::ws, result);

            if (!jm.completeJob(jobId, clientFd, result)) {
                cm.sendToClient(clientFd, "ERROR JOB_COMPLETION_FAILED\n");
                break;
            }

            cm.sendToClient(clientFd,
                "JOB_RESULT_ACCEPTED " + std::to_string(jobId) + "\n");

            break;
        }

        case MessageType::AssignJob: {
            cm.sendToClient(clientFd, "ERROR UNAUTHORIZED\n");
            break;
        }

        case MessageType::Unknown:
        default: {
            cm.sendToClient(clientFd, "ERROR UNKNOWN_COMMAND\n");
            break;
        }
    }
} //completed with AI

//using the old single server to client now in a func so we can have threads of clients
void handleClient(std::shared_ptr<Socket> client, ClientManager& cm, WorkerManager& wm, JobManager& jm){
    string pending;
    constexpr size_t MAX_MESSAGE_SIZE = 64 * 1024;

    try {
        while(true){
            char buffer[1024];
            auto bytesRecieved = client->receive(buffer, sizeof(buffer));

            if(bytesRecieved == 0){
                cout << "[Client " << client->getfd()
                     << "] has disconnected" << endl;
                break;
            }

            pending.append(buffer, bytesRecieved);
            size_t complete = pending.find('\n');

            while(complete != string::npos){
                if(complete > MAX_MESSAGE_SIZE){
                    throw std::runtime_error("Message too large");
                }

                string message = pending.substr(0, complete);
                pending.erase(0, complete + 1);

                cout << "Received " << message.size()
                     << " bytes from client " << client->getfd() << endl;

                routeMessage(message, client->getfd(), cm, wm, jm);

                complete = pending.find('\n');
            }

            if(pending.size() > MAX_MESSAGE_SIZE){
                throw std::runtime_error("Message too large");
            }
        }
    } catch(const std::exception& e){
        cerr << "[Client " << client->getfd()
             << "] Error: " << e.what() << endl;
    }

    wm.removeWorker(client->getfd());
    cm.removeClient(client->getfd());
}

void handleConsole(ClientManager& cm){
    string command;
    CreateClientCmdType createCmd;
    while(getline(cin, command)){
        istringstream iss(command);
        string type;
        int fd;
        string message;
        iss >> type;
        ClientCmdType ctype = createCmd(type);
        switch(ctype){
            case ClientCmdType::Send:
                if(!(iss >> fd)){
                    cout << "Invalid fd, try again" << endl;
                    break;
                }
                getline(iss >> std::ws, message);
                cm.sendToClient(fd, "[Server] " + message + '\n');
                break;
            
            case ClientCmdType::Broadcast:
                getline(iss >> std::ws, message);
                cm.broadcast("[Server] " + message + '\n');
                break;
            
            default:
                break;
        }
    }
}

int main(){
    std::signal(SIGPIPE, SIG_IGN);
    TcpServer sv(9000);
    sv.listen();
    cout << "bounded and listening, waiting for client connection" << endl;
    ClientManager cm;
    WorkerManager wm;
    JobManager jm;

    thread consoleThread(handleConsole, ref(cm));
    consoleThread.detach();
    while(true){
        auto client1 = std::make_shared<Socket>(sv.accept());

        cout << "[CLIENT " << client1->getfd() << " HAS CONNECTED]" << endl;

        cm.addClient(client1);

        thread t(handleClient, client1, ref(cm), ref(wm), ref(jm));//create the thread for the client to exist on
        t.detach();
    }
}