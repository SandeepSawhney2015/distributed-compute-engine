#include "include/networking/TcpServer.hpp"
#include <iostream>

using namespace std;

int main(){
    TcpServer(9000);
    cout << "binded on port 9000!" << endl;
}