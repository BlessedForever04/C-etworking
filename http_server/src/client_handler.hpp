#pragma once
#include "http_parser.hpp"

void dd_api(int client_fd);
void handle_client(int client_fd);
void serve_request(int client_fd, Request_t request);
void my_api(int client_fd);
