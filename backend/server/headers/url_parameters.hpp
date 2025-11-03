#ifndef MY_URL_PARAMS_HPP_GUARD
#define MY_URL_PARAMS_HPP_GUARD

#include <string>
#include <map>
#include <vector>
#include "utils.hpp" 

#define Base std::map<std::string, std::string>

class UrlParams
    : private Base 
{
public:
    using Base::begin;
    using Base::cbegin;
    using Base::end;
    using Base::cend;

    using Base::size;
    using Base::empty;

    explicit
    UrlParams(std::string_view);

    std::string const& get(std::string const&) const;
    std::string const& get(std::string const&, std::string) const;

    template <class T>
    T get(std::string const& paramName) const {
        return utils::fromStr<T>(paramName);
    }

    template <class T>
    T get(std::string const& paramName, T defaultValue) const {
        if (auto it = find(paramName); it != end()) {
            return utils::fromStr<T>(it->second);
        }
        return defaultValue;
    }

private:
    mutable std::vector<std::string> defaultValuesBuff{};
};

#undef Base
#endif