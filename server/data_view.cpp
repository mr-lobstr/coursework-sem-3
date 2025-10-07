#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <map>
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

class Row
    : public pqxx::row
{
public:
    Row(pqxx::row row_)
        : row{row_}
    {
        for (size_t i = 0; i < size(); ++i) {
            nameMap_.emplace((*this)[i].name(), i);
        }
    }

    std::size_t find(std::string_view columnName) const {
        if (auto it = nameMap_.find(columnName); it != nameMap_.end()) {
            return it->second;
        }
        return -1;
    }

    pqxx::row::reference get(std::size_t ind) const {
        if (ind >= size() or ind == -1) {
            throw std::out_of_range{"index"};
        }
        return (*this)[ind];
    }

    pqxx::row::reference get(std::string_view columnName) const {
        if (auto ind = find(columnName); ind != -1 ) {
            return get(ind);
        }
        throw Runtime(R"(unknown column name^ "%s")", columnName);
    }

private:
    std::map<std::string_view, std::size_t> nameMap_{};
};

int main() {

}