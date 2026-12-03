#include "include/networking/TcpServer.hpp"
#include <iostream>

using namespace std;

int main(){
    TcpServer sv(9000);
    sv.listen();
    cout << "bounded and listening, waiting for client connection" << endl;
    
    Socket client1 = sv.accept();

    cout << "client connected!" << endl;
    cout << client1.getfd() << endl;
    cin.get();//waits for enter to close out program
}