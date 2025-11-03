#ifndef MY_REQUEST_HPP_GUARD
#define MY_REQUEST_HPP_GUARD

#include <string_view>
#include <type_traits>
#include <optional>
#include <nlohmann/json.hpp>
#include <boost/beast/http.hpp>
#include "request_context.hpp"

#define BoostReq\
    boost::beast::http::request<boost::beast::http::string_body>

class Request: public BoostReq {
public:
    template <
        class... Ts,
        class=utils::EnableIfConstruct<BoostReq, Ts...>
    >
    Request(Ts&&... ts)
        : BoostReq{std::forward<Ts>(ts)...}
    {}

    nlohmann::json jBody() const;

    std::string_view header(std::string_view) const;
    std::string_view header(boost::beast::http::field) const;

    void createContext();
    Context& context() noexcept;
    Context const& context() const noexcept;

    Endpoint const& resolve(Resolver const&);

private:
    std::optional<Context> context_;
};

#undef BoostReq
#endif