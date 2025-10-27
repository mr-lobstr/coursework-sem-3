#ifndef MY_PATH_PARAMETERS_HPP_GUARD
#define MY_PATH_PARAMETERS_HPP_GUARD

#include <string>
#include <map>
#include "utils.hpp"

class PathParams {
public:
    PathParams() noexcept = default;

    void add(std::string paramName, std::string paramValue);
    std::string get(std::string const& paramName) const;

    template <class T>
    T get(std::string const& paramName) const {
        return utils::fromStr<T>(get(paramName));
    }

private:
    std::map<std::string, std::string> params_{};
};

#endif