#ifndef FORMAT_LITERAL_HPP_GUARD
#define FORMAT_LITERAL_HPP_GUARD

#include <string>
#include <boost/format.hpp>

namespace http_tools {

    boost::format operator""_fmt(char const* cStr, std::size_t size) {
        return boost::format(std::string(cStr, size));
    }

}

#endif