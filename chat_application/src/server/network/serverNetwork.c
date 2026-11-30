#include <sys/socket.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include "serverNetwork.h"
#include "../protocol/protocol.h"
#include "../../shared/recv_all/recv_all.h"

int createTCPIpv4Socket(){
    return socket(AF_INET, SOCK_STREAM, 0); // domain : AF_INET (IP4), type : SOCK_STREAM (TCP), protocol : 0 (Default for TCP)
}

struct sockaddr_in createSocketAddress(const char *ip_address, uint16_t port){
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    inet_pton(AF_INET, ip_address, &address.sin_addr);
    return address;
}

void *receiveDataFromClient(void *arg){
    int socketFD = *(int*)arg;
    struct packetHeader header = {0};

    while(1){
        ssize_t byteReceived = recvAll(socketFD, &header, sizeof(header));
        if(byteReceived == (ssize_t)sizeof(header)){
            manageServerProtocol(header, socketFD);
        } 
        else {
            printf("Didn't receive any header, data corrupted.\n");
            break;
        }
    }
    close(socketFD);
    return NULL;
}

void receiveAndManageIncomingDataOnSaperateThread(int clientFD){
    pthread_t clientThread;
    if(pthread_create(&clientThread, NULL, receiveDataFromClient, &clientFD) != 0){
        return;
    }
    pthread_detach(clientThread);
}

void acceptAndManageClientsConnections(int serverSocketFD){
    while(1){
        int clientFD = acceptIncomingClientConnection(serverSocketFD);
        receiveAndManageIncomingDataOnSaperateThread(clientFD);
    }
}

int acceptIncomingClientConnection(int serverSocketFD){
    struct sockaddr_in clientAddress;
    socklen_t clientAddressSize = sizeof(struct sockaddr_in); 
    // Returns the connected client's FD
    return accept(serverSocketFD, (struct sockaddr*) &clientAddress, &clientAddressSize);    
}
