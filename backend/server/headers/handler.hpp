#ifndef MY_HANDLER_HPP_GUARD
#define MY_HANDLER_HPP_GUARD

#include "resolver.hpp"
#include "response.hpp"

class Handler {
public:
    explicit Handler(Endpoints const&);

    Response handle(Request&) const;

private:
    Resolver resolver_;
};

#endif