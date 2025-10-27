#include "../headers/path_parameters.hpp"
#include "../headers/runtime_error.hpp"

using namespace std;

void PathParams::add(string paramName, string paramValue) {
    params_.emplace(
        move(paramName),
        move(paramValue)
    );
}

string PathParams::get(string const& paramName) const {
    if (auto it = params_.find(paramName); it != params_.end()) {
        return it->second;
    }
    Runtime("unknown path parameter`s name: '%s'", paramName);
}