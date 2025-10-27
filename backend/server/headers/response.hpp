#ifndef MY_RESPONSE_HPP_GUARD
#define MY_RESPONSE_HPP_GUARD

#include <boost/beast/http.hpp>
#include <nlohmann/json.hpp>
#include <boost/format.hpp>
#include "request.hpp"
#include "http_errors.hpp"

#define BoostResp\
    boost::beast::http::response<boost::beast::http::string_body>

class Response: public BoostResp {
    using Base = BoostResp;

public:
    Response(unsigned);
    Response(HttpError const&);
    Response(nlohmann::json const&, unsigned);
    Response(Code);
    Response(nlohmann::json const&, Code = Code::ok);

    Response(Request const&, unsigned);
    Response(Request const&, HttpError const&);
    Response(Request const&, nlohmann::json const&, unsigned);
    Response(Request const&, Code = Code::ok);
    Response(Request const&, nlohmann::json const&, Code = Code::ok);

    void data(Request const&);

    void body(boost::format const&);
    void body(std::string_view);
    void body(nlohmann::json const&);
};

#undef BoostResp
#endif