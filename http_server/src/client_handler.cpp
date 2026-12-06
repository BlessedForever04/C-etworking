#include "http_parser.hpp"
#include "client_handler.hpp"

#include <cerrno>
#include <sys/socket.h>
#include <unistd.h>

void send_response(int client_fd, const std::string& response){
    size_t sent = 0;
    while(sent < response.size()){
        ssize_t result = send(client_fd, response.data() + sent, response.size() - sent, MSG_NOSIGNAL);
        if(result < 0 && errno == EINTR) continue;
        if(result <= 0) return;
        sent += static_cast<size_t>(result);
    }
}

void serve_request(int client_fd, Request_t request){
    if(request.target == "/my_api"){
        my_api(client_fd);
        return;
    }

    const std::string body = "Not Found";
    const std::string response =
        "HTTP/1.1 404 Not Found\r\n"
        "Content-Type: text/plain; charset=utf-8\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n"
        "Connection: close\r\n\r\n" + body;
    send_response(client_fd, response);
}

void my_api(int client_fd){
    const std::string body = "Hellu";
    const std::string output =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain; charset=utf-8\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n"
        "Connection: close\r\n"
        "Server: Zhandu-bam\r\n"
        "Allow: GET\r\n\r\n" + body;

    send_response(client_fd, output);
}

void handle_client(int client_fd){
    std::string str_request;
    char buffer[1024];
    Request_t request;
    constexpr size_t max_request_size = 16 * 1024;
    Parse_status status = Parse_status::Wait;

    while(str_request.size() < max_request_size){
        ssize_t received_bytes = recv(client_fd, buffer, sizeof(buffer), 0);
        if(received_bytes < 0){
            if(errno == EINTR) continue;
            break;
        }
        if(received_bytes == 0) break;

        str_request.append(buffer, static_cast<size_t>(received_bytes));
        status = parse_request(str_request, &request);
        if(status != Parse_status::Wait) break;
    }

    if(status == Parse_status::Done){
        print_request(request);
        serve_request(client_fd, request);
    }
    close(client_fd);
}
