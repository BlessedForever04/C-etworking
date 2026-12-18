#include "http_parser.hpp" 

void send_response(int client_fd, const std::string& response);
std::string build_response(size_t body_size);
bool serve_file(int client_fd, const char* path);
void my_api(int client_fd);
void serve_request(int client_fd, std::string request_target);
