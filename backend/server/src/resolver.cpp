#include "../headers/resolver.hpp"
#include "../headers/http_errors.hpp"
#include "../headers/utils.hpp"

using namespace std;
using namespace utils;

Resolver::Resolver(Endpoints const& endpoints)
    : endpoints_{endpoints}
{}


void Resolver::validatePath(string const& path) {
    static regex r{R"((/\w+)+)"};

    if (not regex_match(path, r)) {
        throw BadRequest{"bad path"};
    }
}


Endpoint const& Resolver::resolve(Method method, string const& path, PathParams& params) const
try {
    return resolve(path, params).at(method);
} catch (out_of_range) {
    throw MethodNotAllowed{};
}

namespace {
using PathTree = Endpoints::PathTree;

auto segmentProcess(PathParams& params) {
    return [&params] (PathTree const& tree, string const& segment) {
        auto it = tree.find(segment);

        if (it == tree.end()) {
            if (it = tree.find(":"); it != tree.end()) {
                auto name = it->first.substr(1);
                params.add(name, segment);
            } else {
                throw NotFound{"unknown segment '%s' in path", segment};
            }
        }
        return &it->second;
    };
}
}


MethodsMap const& Resolver::resolve(string const& path, PathParams& params) const {
    validatePath(path);

    auto it = endpoints_.staticPaths.find(path);
    if (it != endpoints_.staticPaths.end()) {
        return it->second;
    }

    regex r{R"(/(\w+|:\w+))"};
    auto root = &endpoints_.pathsRoot;
    auto process = segmentProcess(params);

    for (auto segment : sregexRange(r, path)) {
        root = process(*root, segment[1].str());
    }
    if (root->methodMap.empty()) {
        throw NotFound{R"(unknown path)"};
    }
    return root->methodMap;
}