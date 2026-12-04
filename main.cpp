#include "include/networking/TcpServer.hpp"
#include <iostream>
#include <string>

using namespace std;

int main(){
    TcpServer sv(9000);
    sv.listen();
    cout << "bounded and listening, waiting for client connection" << endl;

    Socket client1 = sv.accept();

    cout << "client connected!" << endl;
    cout << client1.getfd() << endl;
    while(true){
        char buffer[1024];
        auto bytesRecieved = client1.receive(buffer, sizeof(buffer));
        if(bytesRecieved == 0){
            break;//client disconnected
        }
        cout << "Recieved " << bytesRecieved << " bytes from client" << endl;
        cout.write(buffer, bytesRecieved);
        string response;
        getline(cin, response);
        response += '\n';
        client1.send(response.data(), response.size()); //.data() yields the contiguous, underlying array in response
    }
    cout << "All clients have disconnected, shutting down server" << endl;
    cin.get();//waits for enter to close out program
}