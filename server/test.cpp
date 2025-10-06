#include <iostream>
#include <map>
#include <algorithm>
#include <string>
#include <functional>
#include <variant>
#include <regex>
#include <string_view>
#include <set>
#include <charconv>

#include <boost/format.hpp>
#include <boost/beast/http.hpp>
#include <boost/range/iterator_range.hpp>
#include <boost/url/url.hpp>

#include <nlohmann/json.hpp>

#include "./http_error_exceptions.hpp"
#include "./utilits.hpp"

using namespace std;
using namespace boost::beast;
using boost::iterator_range;
using boost::make_iterator_range;
using boost::urls::url;

using json = nlohmann::json;

using namespace http_tools;


struct Endpoint { int i = 90; };

using Method = http::verb;
using PathParams = std::map<std::string, std::string>;
using MethodsMap = std::map<Method, Endpoint>;


class Endpoints {
    struct SegmentCompare {
        bool operator()(std::string const& seg1, std::string const& seg2) const {
            return std::less<std::string>{}(
                seg1[0] == ':' ? ":" : seg1,
                seg2[0] == ':' ? ":" : seg2
            );
        };
    };

    struct PathTree
        : std::map<std::string, PathTree, SegmentCompare>
    {
        MethodsMap methodMap{};
    };

private:
    friend class Router;
    friend class Resolver;

    std::map<std::string, MethodsMap> staticPaths{};
    PathTree pathsRoot{};
};


class Router {
    Endpoints& endpoints_;

private:
    MethodsMap& route(std::string const& path) {
        // validatePath(path);

        if (in(':', path)) {
            return endpoints_.staticPaths[path];
        }

        set<string> params{};
        auto nextNode = [&](auto& tree, auto segment) {
            if (segment[0] == ':') {
                if (in(segment, params)) {
                    throw Runtime("parameter \"%s\" repeated", segment);
                }

                auto it = tree.find(":");
                if (it != tree.end() and it->first != segment) {
                    throw Runtime(
                        "conflict parameters: \"%s\" and \"%s\"",
                        it->first,
                        segment
                    );
                }
                params.insert(segment);
            }
            return &tree[segment];
        };

        regex r{R"(/(\w+|:\w+))"};
        auto root = &endpoints_.pathsRoot;

        for (auto segment : sregexRange(r, path)) {
            root = nextNode(*root, segment[1].str());
        }
        return root->methodMap;
    }

public:
    Router(Endpoints& endpoints)
        : endpoints_{endpoints}
    {}

    static
    void validatePath(std::string const& path) {
        regex r{R"((/\w+|/:\w+)+)"};
        if (not regex_match(path, r)) {
            throw Runtime("uncorrect path");
        }
    }

    Endpoint& route(Method method, std::string const& path) try {
        return route(path)[method];
    } catch (exception const& e) {
        throw Runtime(
            "during routing endpoint \"%s %s\": %s",
            to_string(method),
            path,
            e.what()
        );
    }    
};


class Resolver {
public:
    Resolver(Endpoints const& endpoints)
        : endpoints_{endpoints}
    {}

    static
    void validatePath(std::string const& path) {
        regex r{R"((/\w+)+)"};
        if (not regex_match(path, r)) {
            throw BadRequest{"bad path"};
        }
    }

    std::pair<Endpoint const&, PathParams> resolve(Method method, std::string const& path) try {
        auto [methodMap, params] = resolve(path);
        return {methodMap.at(method), params};        
    } catch (out_of_range) {
        throw MethodNotAllowed{};
    }

private:
    std::pair<MethodsMap const&, PathParams> resolve(std::string const& path) {
        validatePath(path);

        auto it = endpoints_.staticPaths.find(path);
        if (it != endpoints_.staticPaths.end()) {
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

        regex r{R"(/(\w+|:\w+))"};
        auto root = &endpoints_.pathsRoot;

        for (auto segment : sregexRange(r, path)) {
            root = nextNode(*root, segment[1].str());
        }
        return {root->methodMap, params};
    }

private:
    Endpoints const& endpoints_;
};

#define Base std::map<std::string, std::string>

class PathParameters
    : public Base
{
public:
    PathParameters() = default;

    template <
        class... Ts,
        class=std::enable_if_t<std::is_constructible_v<Base, Ts...>>
    >
    PathParameters(Ts&&... ts)
        : Base{std::forward<Ts>(ts)...}
    {}

    std::string& operator[](std::string const&) = delete;
    std::string const& operator[](std::string const&) const = delete;
    
    std::string& at(std::string&&) = delete;
    std::string& at(std::string const&) = delete;
    std::string const& at(std::string&&) const = delete;
    std::string const& at(std::string const&) const = delete;
    

    std::string get(std::string const& paramName) const {
        if (auto it = find(paramName); it != end()) {
            return it->second;
        }
        Runtime(R"(unknown path parameter`s name: "%s")", paramName);
    }

    template <class T>
    T get(std::string const& paramName) const {
        return fromStr<T>(paramName);
    }
};

#undef Base

#define Base std::map<std::string, std::string>

class UrlParameters
    : public Base
{
public:
    UrlParameters() = default;

    UrlParameters(boost::urls::url const& url) {
        for (auto [name, value, _]: url.encoded_params()) {
            emplace(name, value);
        }
    }

    std::string& operator[](std::string const&) = delete;
    std::string const& operator[](std::string const&) const = delete;
    
    std::string& at(std::string&&) = delete;
    std::string& at(std::string const&) = delete;
    std::string const& at(std::string&&) const = delete;
    std::string const& at(std::string const&) const = delete;
    

    std::string const& get(std::string const& paramName) const {
        if (auto it = find(paramName); it != end()) {
            return it->second;
        }
        Runtime(R"(unknown url query parameter`s name: "%s")", paramName);
    }

    std::string const& get(std::string const& paramName, std::string defualtValue) const {
        if (auto it = find(paramName); it != end()) {
            return it->second;
        }
        defaultValuesBuff.emplace_back(move(defualtValue));
        return defaultValuesBuff.back();
    }

    template <class T>
    T get(std::string const& paramName) const {
        return fromStr<T>(paramName);
    }

    template <class T>
    T get(std::string const& paramName, T defaultValue) const {
        if (auto it = find(paramName); it != end()) {
            return fromStr<T>(it->second);
        }
        return defaultValue;
    }

private:
    mutable std::vector<std::string> defaultValuesBuff{};
};

#undef Base

#define BoostReq http::request<http::string_body>

class Request
    : public http::request<http::string_body>
{
    using UrlParams = std::map<std::string, std::string>;

public:
    template <
        class... Ts,
        class=std::enable_if_t<std::is_constructible_v<BoostReq, Ts...>>
    >
    Request(Ts&&... ts)
        : BoostReq{std::forward<Ts>(ts)...}
    {}

    void pathParams(PathParams& params) {
        pathParams_ = params;
    }

    PathParameters const& pathParams() const noexcept {
        return pathParams_;
    }

    UrlParameters const& urlParams() const noexcept {
        return urlParams_;
    }

    nlohmann::json jBody() const {
        return json::parse(body());
    }

private:
    PathParameters pathParams_{};
    UrlParameters urlParams_{};
};

#undef BoostReq


#define POST Method::post


int main() try {
    Endpoints endpoints{};
    Router router{endpoints};
    router.route(Method::get, "/items").i = 91;
    router.route(POST, "/items").i = 78;
    router.route(Method::get, "/items/:id/value").i = 67;
    router.route(Method::delete_, "/items/ii/:id").i = 45;
    router.route(Method::delete_, "/items/ii/:id/op/:pum_id/:res_id").i = 56;
    // router.route(Method::post, "/items/l/:id2/oo/:id2");

    Resolver resolver{endpoints};

    auto f = [&](Method m, string const& path) {
        auto [e, p] = resolver.resolve(m, path);
        cout << e.i << endl;
        for (auto [k, v] : p) {
            cout << k << ":" << v << endl;
        }
        cout << endl;
    };

    f(Method::get, "/items");
    f(Method::post, "/items");
    f(Method::get, "/items/173/value");
    f(Method::delete_, "/items/ii/56");
    f(Method::delete_, "/items/ii/90/op/56/34");

    int u;    cout << u;
} catch (exception const& e) {
    cout << endl << e.what() << endl;
}