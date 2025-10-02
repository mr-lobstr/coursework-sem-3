#include <iostream>
#include <map>
#include <algorithm>
#include <string>
#include <functional>
#include <variant>
#include <regex>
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



struct Pass {};


class Router {
    struct Node {
        std::map<std::string, Node> subTree{};
        Pass _{};
    };

    std::map<std::string, Pass> staticPaths{};
    std::map<std::string, Node> pathsTree{};

public:
    Pass& route(std::string const& path) {
        regex r{R"((/\w+|/:\w+)+)"};
        smatch match{};
        if (not regex_match(path, match, r)) {
            //err
        }

        if (not has(path, ':')) {
            if (has(staticPaths, path)) {
                //err
            }
            return staticPaths[path];
        }

        auto [it, alreadyExist] = pathsTree.try_emplace(match[1], Node{});

        for (size_t i = 2; i < match.size(); ++i) {
            tie(it, alreadyExist) = it->second.subTree.try_emplace(match[i], Node{});
        }

        if (alreadyExist) {
            // err
        }
        return it->second._;
    }
    
};

int main() {

}