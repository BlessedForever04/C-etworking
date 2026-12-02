#include <string>
#include <unordered_map>

struct Request_t{
    std::string method;
    std::string target;
    std::string version; 
    std::unordered_map <std::string, std::string> headers;
    std::string body;
};

Request_t parse_request(std::string raw_request){
    Request_t parsed_request;
     
    return parsed_request;
}
