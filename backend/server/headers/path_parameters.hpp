#ifndef MY_PATH_PARAMETERS_HPP_GUARD
#define MY_PATH_PARAMETERS_HPP_GUARD

#include <string>
#include <map>
#include "utils.hpp"

#define Base std::map<std::string, std::string>

class PathParams: private Base {
public:
    using Base::begin;
    using Base::cbegin;
    using Base::end;
    using Base::cend;

    using Base::size;
    using Base::empty;

    PathParams() noexcept = default;

    void add(std::string paramName, std::string paramValue);
    std::string get(std::string const& paramName) const;

    template <class T>
    T get(std::string const& paramName) const {
        return utils::fromStr<T>(get(paramName));
    }   
};

#undef Base
#endif