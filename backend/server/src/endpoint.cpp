#include <ostream>
#include "../headers/endpoint.hpp"
#include "../headers/app.hpp"
#include "../headers/format_literal.hpp"

using namespace std;

Endpoint::Endpoint(Method method, string_view path)
    : method_{method}
    , path_{path}
{
    App::log()("create new endpoint: %s %s"_fmt % method % path);
}


Method const& Endpoint::method() const noexcept {
    return method_;
}


string const& Endpoint::path() const noexcept {
    return path_;
}


HandleProcess& Endpoint::handleProcess() noexcept {
    return handleProcess_;
}


HandleProcess const& Endpoint::handleProcess() const noexcept {
    return handleProcess_;
}
