#include "http_parser.hpp" 
#include <cstdint>

bool send_all(int client_fd, const std::string& response);
std::string build_response(uint16_t response_code, std::string reason_phrase, std::string content_type, size_t body_size, std::string connection, std::string body = "");
bool serve_file(int client_fd, const char* target, std::string connection);
void my_api(int client_fd);
void serve_request(int client_fd, std::string request_target, std::string connection);
