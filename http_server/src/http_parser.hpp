#pragma once
#include <string>

struct Request_t;

enum class Parse_status;

Parse_status parsing_status(std::string buffer);
Parse_status parse_request(std::string_view raw_request, struct Request_t *r);
