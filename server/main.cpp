#include "UdpServer.h"
#include <iostream>

int main() {
    UdpServer server(8080);
    std::cout << "Server listening on port 8080...\n";
    server.run();
    return 0;
}