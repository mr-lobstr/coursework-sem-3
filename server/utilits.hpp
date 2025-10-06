#ifndef MY_UTILS_HPP_GUARD
#define MY_UTILS_HPP_GUARD

#include <type_traits>
#include <algorithm>
#include <regex>
#include <charconv>
#include <boost/range/iterator_range.hpp>

namespace http_tools {

    template <class Container, class = void>
    struct HasFindElemS: std::false_type {};


    template <class Container>
    struct HasFindElemS<
        Container,
        std::void_t<decltype(
            std::declval<Container>().find({}) != std::declval<Container>().end()
        )>
    >
        : std::true_type
    {};


    template <class Container>
    using HasFindElem = HasFindElemS<Container>;


    template <class Container>
    constexpr bool HasFindElemV = HasFindElemS<Container>::value;


    template <class C, class T, typename std::enable_if<HasFindElemV<C>, int>::type = 0>
    bool in(T&& t, C const& c) {
        return c.find(std::forward<T>(t)) != c.end();
    }


    template <class C, class T, typename std::enable_if<!HasFindElemV<C>, int>::type = 0>
    bool in(T&& t, C const& c) {
        return find(c.begin(), c.end(), std::forward<T>(t)) == c.end();
    }


    template <class... Ts>
    auto sregexRange(std::regex const& r, Ts&&... ts) {
        auto range = boost::make_iterator_range(std::forward<Ts>(ts)...);
        auto regexIt = std::sregex_iterator{range.begin(), range.end(), r};
        return boost::make_iterator_range(regexIt, std::sregex_iterator{});
    }


    template <class T>
    T fromStr(std::string const& str) {
        T value{};
        auto [ptr, ec] = std::from_chars(str.data(), str.size(), value);

        if(ec != std::errc()) {
            throw std::invalid_argument("conversion failed from \"" + str +"\"");
        }
        return value;
    }
}

#endif