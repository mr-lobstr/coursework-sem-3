#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <pqxx/pqxx>
#include <nlohmann/json.hpp>
#include "./my_runtime_exception.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;

void throwIfNotObject(json const& j) {
    if (not j.is_object()) {
        throw Runtime(R"(JSON type is %s, expected type - object)", j.type_name());
    }
}


std::string getProperty(json const& j, std::string_view property, std::string_view default_ = "") {
    throwIfNotObject(j);

    if (auto it = j.find(property); it != j.end()) {
        return *it;
    }
    if (default_ != "") {
        return string{default_};
    }
    throw Runtime(R"(unknown property name: "%s")", property);
}


void setProperty(json& j, std::string const& property, std::string const& value) {
    throwIfNotObject(j);
    j[property] = value;
}


std::vector<std::string> propertiesNames(json const& j) {
    std::vector<std::string> res{};
    res.reserve(j.size());
    
    for (auto& [name, _] : j.items()) {
        res.emplace_back(name);
    }
    return res;
}



int main() {

}