#ifndef MY_ENDPOINTS_HPP_GUARD
#define MY_ENDPOINTS_HPP_GUARD

#include <string>
#include <map>
#include "endpoint.hpp"

using MethodsMap = std::map<Method, Endpoint>;

class Endpoints {
public:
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

#endif