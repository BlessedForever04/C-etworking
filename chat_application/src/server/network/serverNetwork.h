#pragma once
#include <stdint.h>

int createTCPIpv4Socket();
struct sockaddr_in createSocketAddress(const char *ip_address, uint16_t port);
void *receiveDataFromClient(void *arg);
void *receiveDataFromServer(void *arg);
void receiveAndManageIncomingDataOnSaperateThread(int clientFD);
void acceptAndManageClientsConnections(int serverSocketFD);
int acceptIncomingClientConnection(int serverSocketFD);
