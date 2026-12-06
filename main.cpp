#include "include/networking/TcpServer.hpp"
#include <iostream>
#include <string>
#include <thread>

using namespace std;

//using the old single server to client now in a func so we can have threads of clients
void handleClient(Socket client){
    while(true){
        char buffer[1024];
        auto bytesRecieved = client.receive(buffer, sizeof(buffer));
        if(bytesRecieved == 0){
            cout << "[Client " << client.getfd() << "] has disconnected" << endl;
            return;//client disconnected
        }
        cout << "Recieved " << bytesRecieved << " bytes from client " << client.getfd() << endl;
        cout << "[Client " << client.getfd() << "]";
        cout.write(buffer, bytesRecieved);
        string response = "[Server] ";
        response.append(buffer, bytesRecieved); //configs the server as an echo server so clients dont fight for cin
        client.send(response.data(), response.size()); //.data() yields the contiguous, underlying array in response
    }
}

int main(){
    TcpServer sv(9000);
    sv.listen();
    cout << "bounded and listening, waiting for client connection" << endl;
    while(true){
        Socket client1 = sv.accept();

        cout << "client connected!" << endl;
        cout << client1.getfd() << endl;

        thread t(handleClient, std::move(client1));//create the thread for the client to exist on
        t.detach();
    }
}