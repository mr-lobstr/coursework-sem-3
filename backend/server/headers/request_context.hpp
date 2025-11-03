#ifndef MY_REQUEST_CONTEXT_HPP_GUARD
#define MY_REQUEST_CONTEXT_HPP_GUARD

#include <string>
#include <set>
#include "url_parameters.hpp"
#include "path_parameters.hpp"
#include "user.hpp"
#include "fwd_declare.hpp"

class RequestContext {
public:
    explicit
    RequestContext(Request const &);

    User &user() noexcept;
    PathParams &pathParams() noexcept;
    UrlParams &urlParams() noexcept;
    std::set<std::string> &userRights() noexcept;

    User const &user() const noexcept;
    PathParams const &pathParams() const noexcept;
    UrlParams const &urlParams() const noexcept;
    std::set<std::string> const &userRights() const noexcept;

    template <class T>
    T urlParam(std::string const &paramName) const {
        return urlParams_.get<T>(paramName);
    }

    template <class T>
    T urlParam(std::string const& paramName, T defaultValue) const {
        return urlParams_.get<T>(paramName, defaultValue);
    }

    template <class T>
    T pathParam(std::string const &paramName) const {
        return pathParams_.get<T>(paramName);
    }

    std::string urlParam(std::string const &) const;
    std::string const& urlParam(std::string const&, std::string) const;
    std::string pathParam(std::string const &) const;

private:
    UrlParams urlParams_;
    PathParams pathParams_{};
    User user_{};
    std::set<std::string> userRights_{};
};

using Context = RequestContext;

#endif