#include <boost/url/url.hpp> 
#include "../headers/url_parameters.hpp"
#include "../headers/runtime_error.hpp"

using namespace std;
using boost::urls::url;


UrlParams::UrlParams(std::string_view urlStr) {
    auto url_ = url{urlStr};
    for (auto [name, value, _]: url_.params()) {
        emplace(name, value);
    }
}


string const& UrlParams::get(string const& paramName) const {
    if (auto it = find(paramName); it != end()) {
        return it->second;
    }
    Runtime("unknown url query parameter`s name: '%s'", paramName);
}


string const& UrlParams::get(string const& paramName, string defualtValue) const {
    for (auto const& el : *this) {
        auto c = el;
        auto b = (c.first == paramName);
    }
    
    if (auto it = find(paramName); it != end()) {
        return it->second;
    }
    defaultValuesBuff.emplace_back(move(defualtValue));
    return defaultValuesBuff.back();
}