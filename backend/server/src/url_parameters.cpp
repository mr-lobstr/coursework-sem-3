#include "../headers/url_parameters.hpp"
#include "../headers/runtime_error.hpp"

using namespace std;


UrlParams::UrlParams(boost::urls::url const& url) {
    for (auto [name, value, _]: url.encoded_params()) {
        params_.emplace(name, value);
    }
}


string const& UrlParams::get(string const& paramName) const {
    if (auto it = params_.find(paramName); it != params_.end()) {
        return it->second;
    }
    Runtime("unknown url query parameter`s name: '%s'", paramName);
}


string const& UrlParams::get(string const& paramName, string defualtValue) const {
    if (auto it = params_.find(paramName); it != params_.end()) {
        return it->second;
    }
    defaultValuesBuff.emplace_back(move(defualtValue));
    return defaultValuesBuff.back();
}