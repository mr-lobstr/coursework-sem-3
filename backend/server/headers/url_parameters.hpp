#ifndef MY_URL_PARAMS_HPP_GUARD
#define MY_URL_PARAMS_HPP_GUARD

#include <string>
#include <map>
#include <vector>
#include <boost/url/url.hpp>
#include "utils.hpp"

class UrlParams {
public:
    explicit
    UrlParams(boost::urls::url const&);

    std::string const& get(std::string const&) const;
    std::string const& get(std::string const&, std::string) const;

    template <class T>
    T get(std::string const& paramName) const {
        return utils::fromStr<T>(paramName);
    }

    template <class T>
    T get(std::string const& paramName, T defaultValue) const {
        if (auto it = params_.find(paramName); it != params_.end()) {
            return utils::fromStr<T>(it->second);
        }
        return defaultValue;
    }

private:
    std::map<std::string, std::string> params_{};
    mutable std::vector<std::string> defaultValuesBuff{};
};

#endif