#ifndef MY_RUNTIME_EXCEPTION_HPP_GUARD
#define MY_RUNTIME_EXCEPTION_HPP_GUARD

#include <exception>
#include <boost/format.hpp>

struct Runtime
    : std::runtime_error
{
    Runtime() noexcept
        : std::runtime_error("")
    {}

    explicit Runtime(std::string const& msg)
        : std::runtime_error(msg)
    {}

    explicit Runtime(boost::format const& fmt)
        : Runtime(fmt.str())
    {}

    template <class... Ts>
    Runtime(boost::format fmt, Ts&&... ts)
        : Runtime([&]{
            return (fmt % ... % ts);
        }())
    {}

    template <class... Ts>
    Runtime(std::string const& msg, Ts&&... ts)
        : Runtime(boost::format{msg}, std::forward<Ts>(ts)...)
    {}
};

#endif