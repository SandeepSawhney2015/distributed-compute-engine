#include "include/networking/TcpServer.hpp"
#include "include/class-management/ClientManagerCmdType.hpp"
#include <iostream>
#include <sstream>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include "include/networking/ClientManager.hpp"

using namespace std;

//using the old single server to client now in a func so we can have threads of clients
void handleClient(std::shared_ptr<Socket> client, ClientManager& cm){
    while(true){
        char buffer[1024];
        auto bytesRecieved = client->receive(buffer, sizeof(buffer));
        if(bytesRecieved == 0){
            cout << "[Client " << client->getfd() << "] has disconnected" << endl;
            cm.removeClient(client->getfd());
            return;//client disconnected
        }
        cout << "Recieved " << bytesRecieved << " bytes from client " << client->getfd() << endl;
        cout << "[Client " << client->getfd() << "] ";
        cout.write(buffer, bytesRecieved);
        /*
        string response = "[Server] ";
        response.append(buffer, bytesRecieved); //configs the server as an echo server so clients dont fight for cin
        client.send(response.data(), response.size()); //.data() yields the contiguous, underlying array in response
        */
    }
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
    TcpServer sv(9000);
    sv.listen();
    cout << "bounded and listening, waiting for client connection" << endl;
    ClientManager cm;

    thread consoleThread(handleConsole, ref(cm));
    consoleThread.detach();
    while(true){
        auto client1 = std::make_shared<Socket>(sv.accept());

        cout << "[CLIENT " << client1->getfd() << " HAS CONNECTED]" << endl;

        cm.addClient(client1);

        thread t(handleClient, client1, ref(cm));//create the thread for the client to exist on
        t.detach();
    }
}