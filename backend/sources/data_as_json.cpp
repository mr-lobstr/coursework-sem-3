#include <string>
#include <pqxx/field>
#include "../headers/data_as_json.hpp"

using namespace std;
using namespace pqxx;
using json = nlohmann::json;


bool DataAsJson::has(string_view field) const {
    return j.find(field) != j.end();
}


bool DataAsJson::isNull(string_view field) const {
    return rawGet(field).is_null();
}


json const& DataAsJson::rawGet(std::string_view field) const {
    if (auto it = j.find(field); it != j.end()) {
        return *it;
    }
    throw UnknownField("JSON", field);
}


void paramsAppend(params& ps, json const& j) try {
    if (j.is_null()) {
        ps.append(nullptr);
    } else if (j.is_boolean()) {
        ps.append(j.get<bool>());
    } else if (j.is_number_integer()) {
        ps.append(j.get<int64_t>());
    } else if (j.is_number_unsigned()) {
        ps.append(j.get<uint64_t>());
    } else if (j.is_number_float()) {
        ps.append(j.get<long double>());
    } else if (j.is_string()) {
        ps.append(j.get<string>());
    } else if (j.is_array() or j.is_object()) {
        ps.append(j.dump());
    } else {
        ps.append(nullptr);
    }
} catch (json::type_error const&) {
    ps.append(nullptr);
}


ColNamesAndParams DataAsJson::toNamesParams() const {
    ColumnsNames names{};
    params params{};

    for (auto item : j.items()) {
        names.emplace_back(item.key());
        paramsAppend(params, item.value());
    }
    return {names, params};
}


params DataAsJson::tryToParams(ColumnsNames const& names) const {
    params params{};

    for (auto const& name : names) {
        paramsAppend(params, rawGet(name));
    }

    return params;
}


params DataAsJson::toParams(ColumnsNames const& names) const {
    params params{};

    for (auto const& name : names) {
        try {
            paramsAppend(params, rawGet(name));
        } catch (UnknownField const&) {
            params.append(nullptr);
        }
    }
    return params;
}