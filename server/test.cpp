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

#include "./http_error_exceptions.hpp"
#include "./utilits.hpp"

using namespace std;
using namespace boost::beast;

using namespace http_tools;

// template <class K, class V, class C, class K_>
// bool has(std::map<K, V, C> const& map, K_ const& key) {
//     return map.find(key) != map.end();
// }

// template <class V, class V_>
// bool has(std::set<V> const& set, V_ const& v) {
//     return set.find(v) != set.end();
// }

// bool has(std::string const& str, char c) {
//     return std::find(str.begin(), str.end(), c) != str.end();
// }

// boost::format operator""_fmt(char const* cStr, std::size_t size) {
//     return boost::format(string(cStr, size));
// }

// struct Runtime
//     : std::runtime_error
// {
//     Runtime(std::string const& msg)
//         : std::runtime_error(msg)
//     {}

//     Runtime(boost::format const& fmt)
//         : Runtime(fmt.str())
//     {}

//     template <class... Ts>
//     Runtime(boost::format fmt, Ts&&... ts)
//         : Runtime([&]{
//             return (fmt % ... % ts);
//         }())
//     {}

//     template <class... Ts>
//     Runtime(std::string const& msg, Ts&&... ts)
//         : Runtime(boost::format{msg}, std::forward<Ts>(ts)...)
//     {}

//     void setPrefix(std::string const& prefix) {
//         runtime_error tmp{prefix + what()};
//         *(runtime_error* )this = runtime_error{prefix + what()};
//     }
// };


struct Endpoint { int i = 90; };

using Method = http::verb;
using PathParams = std::map<std::string, std::string>;

class Router {
    using MethodMap = std::map<Method, Endpoint>;

    struct SegmentCompare {
        bool operator()(std::string const& seg1, std::string const& seg2) const {
            return std::less<std::string>{}(
                seg1[0] == ':' ? ":" : seg1,
                seg2[0] == ':' ? ":" : seg2
            );
        };
    };

    struct Node 
        : std::map<std::string, Node, SegmentCompare>
    {
        MethodMap methodMap{};
    };

    std::map<std::string, MethodMap> staticPaths{};
    std::map<std::string, Node, SegmentCompare> pathsTree{};

public:
    void validatePath(std::string const& path) const {
        regex r{R"((/\w+|/:\w+)+)"};
        smatch match{};
        if (not regex_match(path, match, r)) {
            throw Runtime("uncorrect path");
        }
    }

    MethodMap& route(std::string const& path) {
        validatePath(path);

        if (in(':', path)) {
            return staticPaths[path];
        }

        set<string> params{};
        auto nextNode = [&](auto& tree, string const& segment) {
            if (segment[0] == ':') {
                if (in(segment, params)) {
                    throw Runtime("parameter \"%s\" repeated", segment);
                }

                auto it = tree.find(":");
                if (it != tree.end() and it->first != segment) {
                    throw Runtime(
                        "conflict parameters: \"%s\" and \"%s\"", it->first, segment
                    );
                }

                params.insert(segment);
            }
            return &tree[segment];
        };

        regex r{R"(/(\w+|:\w+))"};
        sregex_iterator segmentIt{path.begin(), path.end(), r}, end{};

        auto pNode = nextNode(pathsTree, (*segmentIt)[1]);
        while (++segmentIt != end) {
            pNode = nextNode(*pNode, (*segmentIt)[1]);
        }
        return pNode->methodMap;
    } 

    Endpoint& route(Method method, std::string const& path) try {
        return route(path)[method];
    } catch (exception const& e) {
        throw Runtime(
            "during routing endpoint \"%s %s\": %s", to_string(method), path, e.what()
        );
    }

    void validateRequestPath(std::string const& path) const {
        regex r{R"((/\w+)+)"};
        smatch match{};
        if (not regex_match(path, match, r)) {
            throw BadRequest{"bad path"};
        }
    }

    std::pair<MethodMap const&, PathParams> resolve(std::string const& path) {
        validateRequestPath(path);

        if (auto it = staticPaths.find(path); it != staticPaths.end()) {
            return {it->second, {}};
        }

        PathParams params{};
        auto nextNode = [&](auto& tree, string const& segment) {
            auto it = tree.find(segment);

            if (it == tree.end()) {
                if (it = tree.find(":"); it != tree.end()) {
                    auto name = it->first.substr(1);
                    params[name] = segment;
                } else {
                    throw NotFound{"resource \"%s\" in path", segment};
                }
            }
            return &it->second;
        };

        regex r{R"(/(\w+))"};
        sregex_iterator segmentIt{path.begin(), path.end(), r}, end{};

        auto pNode = nextNode(pathsTree, (*segmentIt)[1]);
        while (++segmentIt != end) {
            pNode = nextNode(*pNode, (*segmentIt)[1]);
        }
        return {pNode->methodMap, params};
    }

    std::pair<Endpoint const&, PathParams> resolve(Method method, std::string const& path) try {
        auto [methodMap, params] = resolve(path);
        return {methodMap.at(method), params};        
    } catch (out_of_range) {
        throw MethodNotAllowed{};
    }
};

#define POST Method::post


#include <optional>

int main() {
    Router router{};
    router.route(Method::get, "/items").i = 91;
    router.route(POST, "/items").i = 78;
    router.route(Method::get, "/items/:id/value").i = 67;
    router.route(Method::delete_, "/items/ii/:id").i = 45;
    router.route(Method::delete_, "/items/ii/:id/op/:pum_id/:res_id").i = 56;
    // router.route(Method::post, "/items/l/:id2/oo/:id2");

    auto f = [&](Method m, string const& path) {
        auto [e, p] = router.resolve(m, path);
        cout << e.i << endl;
        for (auto [k, v] : p) {
            cout << k << ":" << v << endl;
        }
        cout << endl;
    };

    auto b = HasFindElemV<std::string>;
    cout << b << endl << endl;

    f(Method::get, "/items");
    f(Method::post, "/items");
    f(Method::get, "/items/173/value");
    f(Method::delete_, "/items/ii/56");
    f(Method::delete_, "/items/ii/90/op/56/34");

    string s = "123";
    // s.find('1') == s.end();

    auto it = find(s.begin(), s.end(), '1');
    std::optional oit{it};
    **oit;


    int u;    cout << u;
}