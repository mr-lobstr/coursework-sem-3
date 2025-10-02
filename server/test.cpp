#include <iostream>
#include <map>
#include <algorithm>
#include <string>
#include <functional>
#include <variant>
#include <regex>
#include <span>

#include <boost/format.hpp>
#include <boost/beast/http.hpp>

using namespace std;
using namespace boost::beast;

struct PathNodeHash {
    std::size_t colonHash = hash<string>{}(":");

    std::size_t operator()(string const& pathNode) {
        return pathNode[0] == ':'
                ? colonHash
                : hash<string>{}(pathNode);
    };
};

template <class K, class V, class H>
bool has(std::map<K, V, H> const& map_, K const& key) {
    return map_.find(key) != map_.end();
}

template <class Container, class Value>
bool has(Container const& c, Value const& v) {
    return std::find(c.begin(), c.end(), v) != c.end();
}

boost::format operator""_fmt(char const* cStr, std::size_t size) {
    return boost::format(string(cStr, size));
}

struct Runtime: std::runtime_error {
    Runtime(boost::format const& fmt)
        : std::runtime_error(fmt.str())
    {}
};


struct MethodMap {};

struct Endpoint {};

using Method = http::verb;
using MethodMap = std::map<Method, Endpoint>;

class Router {
    struct Node {
        std::map<std::string, Node> subTree{};
        MethodMap methodMap{};
    };

    std::map<std::string, MethodMap> staticPaths{};
    std::map<std::string, Node> pathsTree{};

public:
    MethodMap& route(std::string const& path) {
        regex r{R"((/\w+|/:\w+)+)"};
        smatch match{};

        if (not regex_match(path, match, r)) {
            throw Runtime("Uncorrect path: \"%s\""_fmt % path);
        }

        if (not has(path, ':')) {
            return staticPaths[path];
        }

        auto [it, _] = pathsTree.try_emplace(match[1], Node{});

        for (size_t i = 2; i < match.size(); ++i) {
            tie(it, _) = it->second.subTree.try_emplace(match[i], Node{});
        }
        return it->second.methodMap;
    }

    Endpoint& route(std::string const& path, Method method) {
        auto [it, alreadyExist] = route(path).try_emplace(method, Endpoint{});
        if (alreadyExist) {
            throw Runtime("Endpoint \"%s %s\""_fmt % to_string(method) % path);
        }
        return it->second;
    }
    
};

int main() {

}