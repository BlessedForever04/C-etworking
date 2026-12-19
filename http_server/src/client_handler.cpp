#include "controller.hpp"

#include <cerrno>
#include <cstdio>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <print>

void handle_client(int client_fd, int epfd){
    std::string str_request;
    char buffer[1024];
    Request_t request;
    constexpr size_t max_request_size = 16 * 1024;
    Parse_status status = Parse_status::Wait;

    while(str_request.size() < max_request_size){
        ssize_t received_bytes = recv(client_fd, buffer, sizeof(buffer), 0);
        if(received_bytes < 0){
            if(errno == EINTR) continue;
            perror("recv");
            if(epoll_ctl(epfd, EPOLL_CTL_DEL, client_fd, nullptr) < 0) perror("epoll_ctl");
            if(close(client_fd) < 0) perror("close");
            return;
        }
        if(received_bytes == 0){
            if (epoll_ctl(epfd, EPOLL_CTL_DEL, client_fd, nullptr) < 0)
                perror("epoll_ctl");
            if (close(client_fd) < 0){
                perror("close");
            }
            else{
                std::print("Closed the client successfully:{}\nReason: {}\n", client_fd, request.headers["connection"]);
            }
            return;
        }

        str_request.append(buffer, static_cast<size_t>(received_bytes));
        status = parse_request(str_request, &request);
        if(status != Parse_status::Wait) break;
    }

    if(status == Parse_status::Done){
        print_request(request);
        serve_request(client_fd, request.target, request.headers["connection"]);

        if(request.headers["connection"] != "keep-alive"){
            if(epoll_ctl(epfd, EPOLL_CTL_DEL, client_fd, nullptr) < 0) perror("epoll_ctl");
            if(close(client_fd) < 0){
                perror("close");
            } else {
                std::print("Closed the client successfully:{}\nReason: {}\n", client_fd, request.headers["connection"]);
            }
        } 
        else{
            epoll_event client_event{};
            client_event.events = EPOLLIN | EPOLLONESHOT;
            client_event.data.fd = client_fd;
            if(epoll_ctl(epfd, EPOLL_CTL_MOD, client_fd, &client_event) < 0){
                perror("epoll_ctl");
                if(close(client_fd) < 0) perror("close");
            }
        }
    }
    else {
        if(epoll_ctl(epfd, EPOLL_CTL_DEL, client_fd, nullptr) < 0) perror("epoll_ctl");
        if(close(client_fd) < 0) perror("close");
    }
}
