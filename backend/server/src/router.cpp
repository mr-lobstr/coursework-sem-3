#include <set>
#include "../headers/router.hpp"
#include "../headers/runtime_error.hpp"
#include "../headers/utils.hpp"
#include "../headers/app.hpp"

using namespace std;
using namespace utils;

Router::Router(Endpoints& endpoints)
    : endpoints_{endpoints}
{}


void Router::validatePath(string_view path) {
    static regex r{R"((/\w+|/:\w+)+)"};

    if (not regex_match(path.begin(), path.end(), r)) {
        throw Runtime("uncorrect path");
    }
}


Endpoint& Router::route(Method method, string const& path)
try {
    auto [it, inserted] = route(path).try_emplace(
        method
      , method
      , path
    );
    if (not inserted) {
        throw Runtime{"endpoint already exist"};
    }
    return it->second;
} catch (Runtime const& e) {
    auto mess = "during route %s %s: %s"_fmt
        % to_string(method)
        % path
        % e.what();

    App::log()(mess);
    throw Runtime{mess};
}

namespace {
using PathTree = Endpoints::PathTree;

auto segmentProcess(set<string>& params) {
    return [&params] (PathTree& tree, string const& segment) {
        if (segment[0] != ':') {
            return &tree[segment];
        }

        if (in(segment, params)) {
            throw Runtime{"parameter '%s' repeated", segment};
        }

        auto [it, insertes] = tree.try_emplace(segment, PathTree{});

        if (insertes or it->first == segment) {
            params.insert(segment);
            return &it->second;
        }

        throw Runtime{
            "conflict parameters: '%s' and '%s'"
            , it->first
            , segment
        };
    };
}
}

MethodsMap& Router::route(string const& path) {
    validatePath(path);

    if (in(':', path)) {
        return endpoints_.staticPaths[path];
    }

    set<string> params{};
    regex r{R"(/(\w+|:\w+))"};
    auto root = &endpoints_.pathsRoot;
    auto process = segmentProcess(params);

    for (auto segment : sregexRange(r, path)) {
        root = process(*root, segment[1].str());
    }
    return root->methodMap;
}