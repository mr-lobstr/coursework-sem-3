#include <boost/url.hpp>
#include "../headers/request.hpp"
#include "../headers/http_errors.hpp"
#include "../headers/resolver.hpp"

using namespace std;
using namespace boost::beast::http;
using boost::urls::url;

using json = nlohmann::json;

nlohmann::json Request::jBody() const {
    return nlohmann::json::parse(body());
}


string_view Request::header(string_view header) const {
    if (auto it = find(header); it != end()) {
        return string_view{it->value()};
    }
    throw BadRequest("header '%s' is missing", header);
}


string_view Request::header(field header) const {
    if (auto it = find(header); it != end()) {
        return string_view{it->value()};
    }
    throw BadRequest("header '%s' is missing", to_string(header));
}


void Request::createContext() {
    context_.emplace(*this);
}


Context& Request::context() noexcept {
    return context_.value();
}


Context const& Request::context() const noexcept {
    return context_.value();
}


Endpoint const& Request::resolve(Resolver const& resolver) {
    return resolver.resolve(
        method(),
        url{target()}.path(),
        context().pathParams()
    );
}