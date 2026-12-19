#include "http_parser.hpp"

#include <string>
#include <print>

Parse_status parsing_status(const std::string& buffer){
    if(buffer.find("\r\n\r\n") != std::string::npos) return Parse_status::Done;
    return Parse_status::Wait;
}

Parse_status parse_request(const std::string& raw_request, struct Request_t *r){
    if(r == nullptr) return Parse_status::Error;

    size_t line_end = raw_request.find("\r\n");
    size_t header_end = raw_request.find("\r\n\r\n");
    if(header_end == std::string::npos) return Parse_status::Wait;
    if(line_end == std::string::npos || line_end > header_end) return Parse_status::Error;

    std::string line = raw_request.substr(0, line_end);

    size_t space1 = line.find(' ');
    if(space1 == std::string::npos) return Parse_status::Error;
    size_t space2 = line.find(' ', space1 + 1);
    if(space2 == std::string::npos) return Parse_status::Error;

    r->method = line.substr(0, space1);
    r->target = line.substr(space1+1, space2 - (space1 + 1));
    r->version = line.substr(space2+1, line_end - (space2 + 1));
    if(r->method.empty() || r->target.empty() || r->version.empty()) return Parse_status::Error;

    size_t current_pos = line_end + 2;

    while(current_pos < header_end){
        line_end = raw_request.find("\r\n", current_pos);
        size_t colon = raw_request.find(':', current_pos);
        if(line_end == std::string::npos || line_end > header_end ||
           colon == std::string::npos || colon >= line_end){
            return Parse_status::Error;
        }

        size_t value_start = colon + 1;
        while(value_start < line_end && (raw_request[value_start] == ' ' || raw_request[value_start] == '\t')){
            ++value_start;
        }
        r->headers[to_lowercase(raw_request.substr(current_pos, colon - current_pos))] =
            to_lowercase(raw_request.substr(value_start, line_end - value_start));
        current_pos = line_end + 2;
    }

    if(r->method == "POST" || r->method == "PUT"){
        parse_request_body(r);
    }
    return Parse_status::Done;
}

void parse_request_body(Request_t *){
    // make a json parser :)
}

void print_request(const Request_t& request){
    std::print("========================REQUEST_START=======================\n");
    std::print("{} {} {}\n", request.method, request.target, request.version);
    for(auto &kv : request.headers){
        std::print("{}: {}\n", kv.first, kv.second);
    }
    std::print("========================REQUEST_END========================\n");
}

/*
GET /something HTTP/1.1\r\n
Host: Localhost:8080\r\n
User-Agent: Mozilla/5.0 Chrome/120.0.0.0 \r\n
Accept: text/html,application/xhtml+xml,application/xml;\r\
nAccept-Encoding: gzip, deflate, br\r\n
cept-Language: en-US\r\n
\r\n
*/
