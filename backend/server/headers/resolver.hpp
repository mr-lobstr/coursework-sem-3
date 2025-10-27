#ifndef MY_RESOLVER_HPP_GUARD
#define MY_RESOLVER_HPP_GUARD

#include <string>
#include <regex>
#include "endpoints.hpp"
#include "path_parameters.hpp"

class Resolver {
public:
    Resolver(Endpoints const&);

    Endpoint const& resolve(Method, std::string const&, PathParams&) const;

    static
    void validatePath(std::string const&);   

private:
    MethodsMap const& resolve(std::string const&, PathParams&) const;

private:
    Endpoints const& endpoints_;
};

#endif