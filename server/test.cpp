#include <iostream>
#include <map>
#include <algorithm>
#include <string>
#include <functional>
#include <variant>
#include <regex>
#include <string_view>
#include <set>

#include <boost/format.hpp>
#include <boost/beast/http.hpp>

using namespace std;
using namespace boost::beast;

struct SegmentCompare {
    bool operator()(std::string const& seg1, std::string const& seg2) const {
        return std::less<std::string>{}(
            seg1[1] == ':' ? ":" : seg1,
            seg2[1] == ':' ? ":" : seg2
        );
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

struct Runtime
    : std::runtime_error
{
    Runtime(std::string const& msg)
        : std::runtime_error(msg)
    {}

    Runtime(boost::format const& fmt)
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


struct Endpoint { int i = 90; };

using Method = http::verb;
using MethodMap = std::map<Method, Endpoint>;

class Router {
    struct Node {
        std::map<std::string, Node, SegmentCompare> subTree{};
        MethodMap methodMap{};
    };

    std::map<std::string, MethodMap> staticPaths{};
    std::map<std::string, Node, SegmentCompare> pathsTree{};

public:
    void validatePath(std::string const& path) {
        regex r{R"((/\w+|/:\w+)+)"};
        smatch match{};
        if (not regex_match(path, match, r)) {
            throw Runtime("uncorrect path");
        }
    }

    MethodMap& route(std::string const& path) {
        validatePath(path);

        if (not has(path, ':')) {
            return staticPaths[path];
        }

        set<string> params{};
        auto nextNode = [&](auto& tree, string const& segment) {
            if (segment[1] == ':') {
                if (has(params, segment)) {
                    throw Runtime("parameter \"%s\" repeated", segment);
                }
                if (has(tree, ":"s)) {
                    auto paramName = tree.find(":")->first;
                    throw Runtime(
                        "conflict parameters: \"%s\" and \"%s\"", paramName, segment
                    );
                }
                params.insert(segment);
            }
            return &tree[segment];
        };

        regex r{R"(/\w+|/:\w+)"};
        sregex_iterator segmentIt{path.begin(), path.end(), r}, end{};

        auto pNode = nextNode(pathsTree, (*segmentIt)[0]);

        while (++segmentIt != end) {
            pNode = nextNode(pNode->subTree, (*segmentIt)[0]);
        }
        return pNode->methodMap;
    } 

    Endpoint& route(Method method, std::string const& path) try {
        auto [it, succes] = route(path).try_emplace(method, Endpoint{});
        if (not succes) {
            throw Runtime("endpoint already exist");
        }
        return it->second;
    } catch (runtime_error const& e) {
        throw Runtime(
            "during routing endpoint \"%s %s\": %s", to_string(method), path, e.what()
        );
    }
    
};

int main() {
    Router router{};
    router.route(Method::get, "/items");
    router.route(Method::post, "/items");
    router.route(Method::get, "/items/:id/value");
    router.route(Method::delete_, "/items/ii/:id");
    router.route(Method::post, "/items/l/:id2/oo/:id2");

    int u;
    cout << u;
}