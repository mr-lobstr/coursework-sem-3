#ifndef MY_FORMAT_LITERAL_HPP_GUARD
#define MY_FORMAT_LITERAL_HPP_GUARD

#include <string>
#include <boost/format.hpp>

inline
boost::format operator""_fmt(char const* cStr, size_t size) {
    return boost::format(std::string(cStr, size));
}

#endif