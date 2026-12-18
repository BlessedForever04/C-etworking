#include "http_parser.hpp"
#include <fcntl.h>
#include <print>
#include <unistd.h>
#include <sys/sendfile.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>

void send_response(int client_fd, const std::string& response){
    size_t sent = 0;
    while(sent < response.size()){
        ssize_t result = send(client_fd, response.data() + sent, response.size() - sent, MSG_NOSIGNAL);
        if(result < 0 && errno == EINTR) continue;
        if(result <= 0) return;
        sent += static_cast<size_t>(result);
    }
    std::print("Response sent successfully!\n");
}

std::string mime_for(std::string_view target){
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
std::string build_response(size_t body_size, std::string_view target){
    const std::string output =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: " + mime_for(target) +"\r\n"
        "Content-Length: " + std::to_string(body_size) + "\r\n"
        "Connection: \r\n" + ("Do something here") + "\r\n"
        "Server: Custom_server\r\n"
        "Allow: GET\r\n\r\n";

    return output;
}

// API helper for handling files
bool serve_file(int client_fd, const char* path){
    int file_fd = open(path, O_RDONLY);
    if(file_fd < 0){
        std::print("No file available: {}\n", path);
        return false;
    }

    struct stat st;
    fstat(file_fd, &st);
    off_t file_size = st.st_size;
    
    std::string output = build_response(file_size, path);
    send(client_fd, output.data(), output.size(), 0);

    off_t offset = 0;
    while(offset < file_size){
        ssize_t sent = sendfile(client_fd, file_fd, &offset, file_size - offset);
        if(sent < 0){
            if(errno == EINTR) continue;
            break;
        }
        if(sent == 0) break;
    }

    close(file_fd);
    return true;
}

// Custom APIs
void my_api(int client_fd){
    const std::string body = "Hello from server!";    
    std::string output = build_response(body.size(), ".html");
    output.append(body);
    send_response(client_fd, output);
}

// Handle APIs
void serve_request(int client_fd, std::string request_target){
    std::print("{}\n", request_target);
    if(request_target == "/api"){
        my_api(client_fd);
        return;
    }
    
    if(request_target == "/"){
        if(serve_file(client_fd, "web/index.html")){
            return;
        }
        return;
    }

    std::string path = "web" + request_target;
    if(path.find("..") != std::string::npos){
        const std::string body = "not found";
        const std::string response =
            "http/1.1 404 not found\r\n"
            "content-type: text/plain; charset=utf-8\r\n"
            "content-length: " + std::to_string(body.size()) + "\r\n"
            "connection: close\r\n\r\n" + body;
        send_response(client_fd, response);
        return;
    }
    
    if(serve_file(client_fd, path.c_str())){
        return;
    }

    const std::string body = "not found";
    const std::string response =
        "http/1.1 404 not found\r\n"
        "content-type: text/plain; charset=utf-8\r\n"
        "content-length: " + std::to_string(body.size()) + "\r\n"
        "connection: close\r\n\r\n" + body;
    send_response(client_fd, response);
}
