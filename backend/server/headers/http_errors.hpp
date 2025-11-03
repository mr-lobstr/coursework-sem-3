#ifndef HTTP_ERROR_EXCEPTION_EXCEPTIONS_HPP_GUARD
#define HTTP_ERROR_EXCEPTION_EXCEPTIONS_HPP_GUARD

#include <string_view>
#include <boost/beast/http/status.hpp>
#include "./runtime_error.hpp"
#include "./format_literal.hpp"

using Code = boost::beast::http::status;

class HttpError: public Runtime {
    Code code_;

public:
    HttpError() noexcept = default;

    template <class... Ts>
    HttpError(Code code, Ts&&... ts)
        : Runtime(std::forward<Ts>(ts)...)
        , code_(code)
    {}
    
    Code code() const noexcept {
        return code_;
    }

    std::string strCode() const {
        using boost::beast::http::obsolete_reason;
        return obsolete_reason(code_);
    }
};


#define HTTP_ERROR(name, code)\
    struct name: public HttpError {\
        template <class... Ts>\
        name(Ts&&... ts)\
            : HttpError(code, std::forward<Ts>(ts)...)\
        {}\
    };


HTTP_ERROR(BadRequest, Code::bad_request)
HTTP_ERROR(Unauthorized, Code::unauthorized)
HTTP_ERROR(NotEnoughRights, Code::forbidden)
HTTP_ERROR(NotFound, Code::not_found)
HTTP_ERROR(MethodNotAllowed, Code::method_not_allowed)
HTTP_ERROR(Conflict, Code::conflict)
HTTP_ERROR(InternalServerError, Code::internal_server_error)

#undef HTTP_ERROR
#endif