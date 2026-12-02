#pragma once
#include <cstdint>

int create_TCP_ipv4_socket();
struct sockaddr_in create_socket_address(const char *ip_address, std::uint16_t port);

