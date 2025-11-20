#ifndef MY_ROUTER_HPP_GUARD
#define MY_ROUTER_HPP_GUARD

#include <string>
#include <string_view>
#include <regex>
#include <set>
#include "endpoints.hpp"

class Router {
public:
    Router(Endpoints&);
    
    Endpoint& route(Method, std::string const&);

    static
    void validatePath(std::string_view);

private:
    MethodsMap& route(std::string const&);
private:
    Endpoints& endpoints_;
};

#endif