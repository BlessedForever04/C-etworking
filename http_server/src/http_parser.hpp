#pragma once
#include <string>
#include <unordered_map>

struct Request_t{
        std::string method;
        std::string target;
        std::string version;
        std::unordered_map <std::string, std::string> headers;
        std::string body;
};

enum class Parse_status{
    Error,
    Done,
    Wait,
};

Parse_status parsing_status(const std::string& buffer);
Parse_status parse_request(const std::string& raw_request, struct Request_t *r);
void parse_request_body(Request_t *r);
void print_request(const Request_t& request);
