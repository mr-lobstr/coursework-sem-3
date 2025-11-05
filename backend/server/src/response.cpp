#include <boost/beast/http/status.hpp>
#include "../headers/response.hpp"

using namespace boost::beast::http;
using json = nlohmann::json;

Response::Response(Code code) {
    keep_alive(false);
    result(code);
    set(field::content_type, "application/json");
}


Response::Response(unsigned code)
    : Response{Code{code}}
{}


Response::Response(json const& j, Code code)
    : Response{code}
{
    body(j);
}


Response::Response(json const& j, unsigned code)
    : Response{j, Code{code}}
{}


Response::Response(Request const& req, Code code)
    : Response{code}
{
    data(req);
}


Response::Response(Request const& req, unsigned code)
    : Response{req, Code{code}}
{}


Response::Response(Request const& req, json const& j, Code code)
    : Response{j, code}
{
    data(req);
}


Response::Response(Request const& req, json const& j, unsigned code)
    : Response{j, Code{code}}
{}


Response::Response(HttpError const& e)
    : Response {
        json{
            {"err", e.what()}
        },
        e.code()
    }
{}


Response::Response(Request const& req, HttpError const& e)
    : Response{e}
{
    data(req);
}


void Response::data(Request const& req) {
    keep_alive(req.keep_alive());
    version(req.version());
}


void Response::body(boost::format const& body) {
    Base::body() = body.str();
    prepare_payload();
}


void Response::body(std::string_view body) {
    Base::body() = body;
    prepare_payload();
}


void Response::body(json const& j) {
    Base::body() = j.dump();
    prepare_payload();
}
