#ifndef MY_ENDPOINT_HPP_GUARD
#define MY_ENDPOINT_HPP_GUARD

#include <boost/beast/http/verb.hpp>
#include "fwd_declare.hpp"
#include "handle_process.hpp"

using Method = boost::beast::http::verb;

class Endpoint {
public:
    Endpoint(Method, std::string_view path);

    HandleProcess& handleProcess() noexcept;

    Method const& method() const noexcept;
    std::string const& path() const noexcept;
    HandleProcess const& handleProcess() const noexcept;

private:
    Method method_{};
    std::string path_{};
    HandleProcess handleProcess_{};
};

#endif