#include "http_parser.hpp"
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <print>
#include <unistd.h>
#include <sys/sendfile.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>

bool send_all(int client_fd, const std::string& response){
    size_t sent = 0;
    while(sent < response.size()){
        ssize_t result = send(client_fd, response.data() + sent, response.size() - sent, MSG_NOSIGNAL);
        if(result < 0){
            if(errno == EINTR) continue;
            perror("send");
            return false;
        }
        if(result == 0){
            std::fprintf(stderr, "send: no bytes sent\n");
            return false;
        }
        sent += static_cast<size_t>(result);
    }
    std::print("Response sent successfully!\n");
    return true;
}

std::string content_type(std::string target){
    if (target.ends_with(".txt"))  return "text/html; charset=utf-8";
    if (target.ends_with(".html")) return "text/html; charset=utf-8";
    if (target.ends_with(".css"))  return "text/css; charset=utf-8";
    if (target.ends_with(".js"))   return "text/javascript; charset=utf-8";
    if (target.ends_with(".json")) return "application/json";
    if (target.ends_with(".png"))  return "image/png";
    if (target.ends_with(".svg"))  return "image/svg+xml";
    if (target.ends_with(".ico"))  return "image/x-icon";
    return "application/octet-stream";
}

// API helper for building responses
std::string build_response(uint16_t response_code, std::string reason_phrase, std::string content_type, size_t body_size, std::string connection, std::string body = ""){
    const std::string output =
        "HTTP/1.1 " + std::to_string(response_code) + " " + reason_phrase+ "\r\n"
        "Content-Type: " + content_type + "\r\n"
        "Content-Length: " + std::to_string(body_size) + "\r\n"
        "Connection: " + connection + "\r\n"
        "Server: Custom_server\r\n"
        "Allow: GET\r\n\r\n" + body;

    return output;
}

// API helper for handling files
bool serve_file(int client_fd, const char* target, std::string connection){
    int file_fd = open(target, O_RDONLY);
    if(file_fd < 0){
        perror("open");
        return false;
    }

    struct stat st;
    if(fstat(file_fd, &st) < 0){
        perror("fstat");
        if(close(file_fd) < 0) perror("close");
        return false;
    }
    off_t file_size = st.st_size;
    
    std::string output = build_response(200, "OK", content_type(target), file_size, connection);
    if(!send_all(client_fd, output)){
        if(close(file_fd) < 0) perror("close");
        return true;
    }

    off_t offset = 0;
    while(offset < file_size){
        ssize_t sent = sendfile(client_fd, file_fd, &offset, file_size - offset);
        if(sent < 0){
            if(errno == EINTR) continue;
            perror("sendfile");
            break;
        }
        if(sent == 0) break;
    }

    if(close(file_fd) < 0) perror("close");
    return true;
}

// Custom APIs
void my_api(int client_fd){
    const std::string body = "Hello from server!";    
    std::string output = build_response(200, "OK", ".html", body.size(), "closed", body);
    send_all(client_fd, output);
}

// Handle APIs
void serve_request(int client_fd, std::string request_target, std::string connection){
    // ================================================================================
    std::print("{}\n", request_target);
    if(request_target == "/api"){
        my_api(client_fd);
        return;
    }
    // ================================================================================
    if(request_target == "/"){
        if(serve_file(client_fd, "web/index.html", connection)){
            return;
        }
        return;
    }
    // ================================================================================
    std::string path = "web" + request_target;
    if(path.find("..") != std::string::npos){
        const std::string body = "not found";
        std::string response = build_response(404, "not found", "text/plain; charset=utf-8", body.size(), "close", body);
        send_all(client_fd, response);
        return;
    }
    // ================================================================================
    if(serve_file(client_fd, path.c_str(), connection)){
        return;
    }
    // ================================================================================
    const std::string body = "not found";
    std::string response = build_response(404, "not found", "text/plain; charset=utf-8", body.size(), "close", body);
    send_all(client_fd, response);
    // ================================================================================
}
