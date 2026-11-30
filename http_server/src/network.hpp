#pragma once
#include <cstdint>

int createTCPIpv4Socket();
struct sockaddr_in createSocketAddress(const char *ip_address, std::uint16_t port);

