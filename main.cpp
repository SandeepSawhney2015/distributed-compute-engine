#include "include/networking/TcpServer.hpp"
#include "include/class-management/ClientManagerCmdType.hpp"
#include <iostream>
#include <sstream>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include "include/networking/ClientManager.hpp"
#include "include/jobs/JobManager.hpp"
#include "include/networking/WorkerHandler.hpp"
#include <csignal>
#include "include/protocol/MessageParser.hpp"
#include <optional>

using namespace std;

string convertStaus(JobStatus js){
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

void routeMessage(const std::string& message, int clientFd, ClientManager &cm, WorkerManager &wm, JobManager &jm){
    ParsedMessage pm = parseMessage(message);

    switch(pm.tp){
        case MessageType::RegisterWorker:
            cm.registerClient(clientFd, ClientRole::Worker);
            wm.addWorker(clientFd, pm.payload);
            break;
        case MessageType::RegisterClient:
            cm.registerClient(clientFd, ClientRole::Client);
            break;
        case MessageType::JobStatus:
            std::istringstream iss(message);
            uint64_t jbId;
            iss >> jbId;
            std::optional<JobStatus> js = jm.getJob(jbId);
            string st;
            if(js != nullopt){
                st = convertStatus(js);
                cm.sendToClient(clientFd, "[Server] JOBSTATUS " + st + '\n');
            } else {
                cm.sendToClient(clientFd, "[Server] JOBSTATUS UNAVAILABLE (NOT REGISTERED JOB) \n");
            }
            break;
        //TODO complete rest of message type responses
    }
}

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

                cout << "[Client " << client->getfd() << "] ";
                cout.write(message.data(), message.size());
                cout << endl;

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