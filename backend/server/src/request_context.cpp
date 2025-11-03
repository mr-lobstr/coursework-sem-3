#include "../headers/request_context.hpp"
#include "../headers/request.hpp"

using namespace std;

RequestContext::RequestContext(Request const& req)
    : urlParams_{req.target()}
{}


PathParams const& RequestContext::pathParams() const noexcept {
    return pathParams_;
}


UrlParams const& RequestContext::urlParams() const noexcept {
    return urlParams_;
}


PathParams& RequestContext::pathParams() noexcept {
    return pathParams_;
}


UrlParams& RequestContext::urlParams() noexcept {
    return urlParams_;
}


User& RequestContext::user() noexcept {
    return user_;
}


User const& RequestContext::user() const noexcept {
    return user_;
}


set<string> const& RequestContext::userRights() const noexcept {
    return userRights_;
}


set<string>& RequestContext::userRights() noexcept {
    return userRights_;
}


string RequestContext::urlParam(string const& paramName) const {
    return urlParams_.get(paramName);
}


string const& RequestContext::urlParam(string const& paramName, string default_) const {
    return urlParams_.get(paramName, default_);
}


string RequestContext::pathParam(string const& paramName) const {
    return pathParams_.get(paramName);
}