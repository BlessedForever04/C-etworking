#pragma once
#include <cctype>
#include <string>
#include <unordered_map>

inline std::string to_lowercase(std::string value){
        for(char& character : value){
                character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
        }
        return value;
}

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
