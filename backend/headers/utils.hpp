#ifndef MY_UTILS_HPP_GUARD
#define MY_UTILS_HPP_GUARD

#include <type_traits>
#include <algorithm>
#include <regex>
#include <chrono>
#include <charconv>
#include <boost/range/iterator_range.hpp>
#include <nlohmann/json.hpp>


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
    return find(c.begin(), c.end(), std::forward<T>(t)) != c.end();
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
    auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value);
    
    if(ec != std::errc()) {
        throw std::invalid_argument("conversion failed from \"" + str +"\"");
    }
    return value;
}


template <class C, class... Ts>
using EnableIfConstruct = std::enable_if_t<std::is_constructible_v<C, Ts...>>;


using Timestamp = std::chrono::system_clock::time_point;

std::string strTime(Timestamp const&);
std::string strTimeWithMs(Timestamp const&);
Timestamp parseTimestamp(std::string const&);

std::chrono::duration<double> getTimeFromConfig(nlohmann::json const&);

template <class D>
D getTimeFromConfig(nlohmann::json const& j) {
    return std::chrono::duration_cast<D>(
        getTimeFromConfig(j)
    );
}

#endif