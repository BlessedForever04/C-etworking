#include "network.hpp"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstdio>
#include <cstdlib>

int create_TCP_ipv4_socket(){
    return socket(AF_INET, SOCK_STREAM, 0); // domain : AF_INET (IP4), type : SOCK_STREAM (TCP), protocol : 0 (Default for TCP)
}

struct sockaddr_in create_socket_address(const char *ip_address, std::uint16_t port){
    struct sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    int result = inet_pton(AF_INET, ip_address, &address.sin_addr);
    if(result < 0){
        perror("inet_pton");
        std::exit(EXIT_FAILURE);
    }
    if(result == 0){
        std::fprintf(stderr, "inet_pton: invalid IPv4 address: %s\n", ip_address);
        std::exit(EXIT_FAILURE);
    }
    return address;
}
