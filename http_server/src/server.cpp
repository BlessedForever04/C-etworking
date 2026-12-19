#include "network.hpp"
#include "client_handler.hpp"

#include <cstdint>
#include <print>
#include <cerrno>
#include <cstdio>
#include <netinet/in.h>
#include <print>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <thread>
#include <unistd.h>

int main(){
    const uint16_t port = 8080; // Change it to 80 later
    const uint8_t max_ready_client_count= 64;
    // Creating socket and address
    int server_socket_fd = create_TCP_ipv4_socket();     
    if(server_socket_fd < 0){
        perror("socket");
        return 1;
    }
    const struct sockaddr_in server_address = create_socket_address("127.0.0.1", port);

    // Binding the address to socket (AKA assigning name to socket)
    int bind_status = bind(server_socket_fd, reinterpret_cast<const struct sockaddr*>(&server_address), sizeof(struct sockaddr_in));
    if(bind_status == 0) std::print("Server binding is successful!\n");
    if(bind_status < 0){
        perror("bind");
        if(close(server_socket_fd) < 0) perror("close");
        return 1;
    }

    int max_waiting_queue = 5;
    int listen_status = listen(server_socket_fd, max_waiting_queue);
    if(listen_status == 0) std::print("Server is listening on port {}..\n", port);
    if(listen_status != 0){
        perror("listen");
        if(close(server_socket_fd) < 0) perror("close");
        return 1;
    }

    std::print("Server logs\n------------------------------\n");

    int epfd = epoll_create1(0);
    if(epfd < 0){
        perror("epoll_create1");
        if(close(server_socket_fd) < 0) perror("close");
        return 1;
    }

    epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = server_socket_fd;
    if(epoll_ctl(epfd, EPOLL_CTL_ADD, server_socket_fd, &ev) < 0){
        perror("epoll_ctl");
        if(close(epfd) < 0) perror("close");
        if(close(server_socket_fd) < 0) perror("close");
        return 1;
    }
    
    epoll_event ready_clients[max_ready_client_count];

    int count = 0;
    
    while(true){
        int n = epoll_wait(epfd, ready_clients, max_ready_client_count, -1);
        if(n < 0){
            if(errno == EINTR) continue;
            perror("epoll_wait");
            break;
        }

        for(int i = 0; i < n; i++){
            int ready_fd = ready_clients[i].data.fd;
            if(ready_fd == server_socket_fd){
                int client_fd = accept4(server_socket_fd, nullptr, nullptr, 0);
                if(client_fd < 0){
                    if(errno == EINTR) continue;
                    perror("accept");
                    continue;
                }

                epoll_event client_event;
                client_event.events = EPOLLIN | EPOLLONESHOT;
                client_event.data.fd = client_fd;
                if(epoll_ctl(epfd, EPOLL_CTL_ADD, client_fd, &client_event) < 0){
                    perror("epoll_ctl");
                    if(close(client_fd) < 0) perror("close");
                }
            }
            else{
                std::print("New thread created: {}\n", count++);
                std::thread client_thread(handle_client, ready_fd, epfd);
                client_thread.detach();
            }
        }
    }

    if(shutdown(server_socket_fd, SHUT_RDWR) < 0) perror("shutdown");
    if(close(server_socket_fd) < 0) perror("close");
    if(close(epfd) < 0) perror("close");
    std::print("------------------------------\n");
    return 0;
}
// Example request
//std::string test_request = "GET / HTTP/1.1\r\nHost: Localhost:8080\r\nUser-Agent: Mozilla/5.0 Chrome/120.0.0.0 \r\nAccept: text/html,application/xhtml+xml,application/xml;\r\nAccept-Encoding: gzip, deflate, br\r\nAccept-Language: en-US\r\n\r\n"; 
