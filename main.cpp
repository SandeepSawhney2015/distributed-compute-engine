#include "include/networking/TcpServer.hpp"
#include <iostream>

using namespace std;

int main(){
    TcpServer sv(9000);
    sv.listen();
    cout << "binded and listening to socket port 9000!" << endl;
    cin.get();//waits for enter to close out program
}