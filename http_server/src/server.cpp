#include "network.hpp"

#include <cstdint>
#include <netinet/in.h>
#include <print>
#include <sys/socket.h>

int main(){
    // Change it to 80 later
    uint16_t port = 8080; 

    // Creating socket and address
    int serverSocketFD = createTCPIpv4Socket();
    const struct sockaddr_in serverAddress = createSocketAddress("127.0.0.1", port);

    // Binding the address to socket (AKA assigning name to socket)
    int bindStatus = bind(serverSocketFD, reinterpret_cast<const struct sockaddr*>(&serverAddress), sizeof(struct sockaddr_in));
    if(bindStatus == 0) std::print("Server binding is successful!\n");
    if(bindStatus < 0){
        perror("bind");
        return 1;
    }

    int maxWaitingQueue = 5;
    int listenStatus = listen(serverSocketFD, maxWaitingQueue);

    if(listenStatus == 0) std::print("Server is listening on port {}..\n", port);
    if(listenStatus != 0){
        perror("listen");
        return 1;
    }

    std::print("Server logs\n------------------------------\n");



    shutdown(serverSocketFD, SHUT_RDWR);
    std::print("------------------------------\n");
    return 0;
}
