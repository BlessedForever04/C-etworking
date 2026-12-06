#include "http_parser.hpp"

#include <string>
#include <print>

Parse_status parsing_status(std::string buffer){
    if(buffer.find("\r\n\r\n") != std::string::npos) return Parse_status::Done;
    return Parse_status::Wait;
}

Parse_status parse_request(std::string raw_request, struct Request_t *r){
    size_t line_end = raw_request.find("\r\n");
    size_t header_end = raw_request.find("\r\n\r\n");

    std::string line = raw_request.substr(0, line_end);

    size_t sp1 = line.find(' ');
    if(sp1 == std::string::npos) return Parse_status::Error;
    size_t sp2 = line.find(' ', sp1 + 1); 
    if(sp2 == std::string::npos) return Parse_status::Error;

    r->method = line.substr(0, sp1);
    r->target = line.substr(sp1+1, sp2 - (sp1 + 1));
    r->version = line.substr(sp2+1, line_end - (sp2 + 1));
    if(r->method.empty() || r->target.empty() || r->version.empty()) return Parse_status::Error;

    size_t current_pos = line_end + 2;

    while(current_pos < header_end){
        line_end = raw_request.find("\r\n", current_pos);
        size_t colon = raw_request.find(':', current_pos);
        r->headers[raw_request.substr(current_pos, colon - current_pos)] = raw_request.substr(colon + 2, line_end - (colon + 2));
        current_pos = line_end + 2;
    }
    return Parse_status::Done;
}

void print_request(Request_t request){
    std::print("{} {} {}\n", request.method, request.target, request.version);
    for(auto &kv : request.headers){
        std::print("{}: {}\n", kv.first, kv.second);
    }
}

/*
GET /something HTTP/1.1\r\n
Host: Localhost:8080\r\n
User-Agent: Mozilla/5.0 Chrome/120.0.0.0 \r\n
Accept: text/html,application/xhtml+xml,application/xml;\r\
nAccept-Encoding: gzip, deflate, br\r\n
Accept-Language: en-US\r\n
\r\n
*/
